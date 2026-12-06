#ifdef GAUGE_EXPERIMENT_NTP
#include "experiment_ntp.h"
#elif defined(GAUGE_EXPERIMENT_RAMP)
#include "experiment_ramp.h"
#elif defined(GAUGE_EXPERIMENT_WIFI_IDLE)
#include "experiment_wifi_idle.h"
#elif defined(GAUGE_EXPERIMENT_OFFLINE)
#include "experiment_offline.h"
#else
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <ctime>
#include <esp_sntp.h>

#include "esp_pwm.h"
#include "network_clock.h"
#include "settings.h"
#include "wifi_portal.h"
#ifdef GAUGE_EXPERIMENT_1158
#include <driver/ledc.h>
#include <NetworkUdp.h>
#endif

namespace {
std::atomic<bool> synced{false};
EspPwm pwm;
gauge::Outputs outputs(pwm);
WifiPortal wifiPortal;

void onTimeSync(struct timeval*) {
    synced.store(true);
}

class EspNetwork : public gauge::NetworkDriver {
public:
    void connect() override {
    }
    void disconnect() override {}
    bool externallyManaged() override { return true; }
    bool connected() override { return wifiPortal.connected(); }
    void startNtp() override {
        sntp_set_time_sync_notification_cb(onTimeSync);
        configTzTime(settings::timezone, settings::ntpServer);
    }
    bool synchronized() override { return synced.load(); }
    void report(gauge::ClockEvent event) override {
        switch (event) {
            case gauge::ClockEvent::unconfigured:
                Serial.println("No WiFi SSID: copy config.example.h to config.h, configure and rebuild. Outputs zero.");
                break;
            case gauge::ClockEvent::connecting: Serial.println("WiFi: connecting."); break;
            case gauge::ClockEvent::wifiTimeout: Serial.println("WiFi: 15s timeout; retry in 30s."); break;
            case gauge::ClockEvent::waitingNtp: Serial.println("WiFi connected; waiting for NTP."); break;
            case gauge::ClockEvent::ntpTimeout: Serial.println("NTP: still waiting after 30s; outputs zero."); break;
            case gauge::ClockEvent::synchronized: Serial.println("NTP synchronized; local time valid."); break;
            case gauge::ClockEvent::disconnected: Serial.println("WiFi disconnected; retry in 30s; holdover if synchronized."); break;
        }
    }
};

EspNetwork network;
gauge::NetworkClock clockState(network);
cli::Snapshot clockSnapshot() {
    cli::Snapshot result;
    result.pwmReady = outputs.ready();
    std::tm local = {};
    const auto epoch = std::time(nullptr);
    result.timeValid = clockState.timeValid() && epoch != static_cast<std::time_t>(-1) &&
                       localtime_r(&epoch, &local) != nullptr;
    if (result.timeValid) result.automatic = gauge::timeFractions(local.tm_hour, local.tm_min, local.tm_sec);
    return result;
}
class SerialBackend : public cli::Backend {
public:
    int available() override { return Serial.available(); }
    char read() override { return static_cast<char>(Serial.read()); }
    void line(const char* text) override { Serial.println(text); }
    cli::Snapshot snapshot() override { return clockSnapshot(); }
    void wifiSetup() override { wifiPortal.setup(); }
    void wifiCancel(uint32_t now) override { wifiPortal.cancel(now); }
    cli::WifiResult wifiSubmit(const portal::Credentials& c, uint32_t now) override { return wifiPortal.submit(c, now); }
    cli::WifiResult wifiPoll() override { return wifiPortal.poll(); }
    std::string wifiStatus() override { return wifiPortal.status(); }
};
SerialBackend serialBackend;
cli::Console console(serialBackend);
uint32_t lastDisplay = 0;
#ifdef GAUGE_EXPERIMENT_1158
NetworkUDP experimentUdp;
uint32_t experimentStart = 0, lastTraffic = 0, sentPackets = 0, failedPackets = 0;
uint32_t lastLoggedPackets = 0, lastLoggedFailures = 0, lastTrafficLog = 0;
int lastSendError = 0;
bool experimentStarted = false, experimentFinished = false;
int experimentPhase = -1;
constexpr int experimentLedPin = 2; // DOIT ESP32 DevKit V1 D2, active high.
// Discard service, at most 20 KiB/s, only to the existing local gateway.
const uint8_t experimentPayload[1024] = {};
void experimentTraffic(uint32_t now) {
    if (!experimentStarted || experimentFinished) return;
    const uint32_t elapsed = now - experimentStart;
    if (elapsed >= 300000) {
        experimentFinished = true;
        experimentUdp.stop();
        wifiPortal.experimentRadio(true);
        digitalWrite(experimentLedPin, LOW);
        Serial.println("EXPERIMENT complete: traffic stopped, normal clock resumed.");
        return;
    }
    const int phase = (elapsed / 30000) % 2;
    if (phase != experimentPhase) {
        experimentUdp.stop();
        wifiPortal.experimentRadio(phase == 1);
        experimentPhase = phase;
        Serial.printf("EXPERIMENT phase: %s\n", phase ? "WIFI ON, reconnect then traffic" : "WIFI OFF, slow LED");
    }
    // Slow: 1 flash/sec when radio is off. Fast: 5 flashes/sec only while sending.
    // LED steadily on marks WiFi on but not yet associated / waiting for traffic.
    if (phase == 0) digitalWrite(experimentLedPin, elapsed % 1000 < 150 ? HIGH : LOW);
    else if (wifiPortal.connected()) digitalWrite(experimentLedPin, elapsed % 200 < 100 ? HIGH : LOW);
    else digitalWrite(experimentLedPin, HIGH);
    if (phase == 0 || now - lastTraffic < 50 || !wifiPortal.connected()) return;
    lastTraffic = now;
    errno = 0;
    bool ok = experimentUdp.beginPacket(WiFi.gatewayIP(), 9) == 1;
    if (ok) ok = experimentUdp.write(experimentPayload, sizeof(experimentPayload)) == sizeof(experimentPayload);
    if (ok) ok = experimentUdp.endPacket() == 1;
    if (ok) ++sentPackets;
    else { ++failedPackets; lastSendError = errno; }
}
#endif
}

void setup() {
    pwm.stop();
#ifdef GAUGE_EXPERIMENT_1158
    pinMode(experimentLedPin, OUTPUT);
    digitalWrite(experimentLedPin, LOW);
#endif
    Serial.begin(115200);
    Serial.println("\033[32mGauge Clock: ESP32 DevKit V1 ready.\033[0m");
    Serial.println("Serial CLI ready: help | status (115200 baud, LF/CRLF, no device echo).");
    if (!outputs.begin(settings::hoursFullScalePercent, settings::minutesFullScalePercent)) {
        Serial.println("PWM fault or invalid calibration: both outputs disabled. No fallback.");
    } else {
        Serial.printf("PWM: hours GPIO%d, minutes GPIO%d, APB, 20 bit, nominal 50 Hz, duty initially zero.\n",
                      settings::hoursPin, settings::minutesPin);
    }
    wifiPortal.begin(settings::ssid, settings::password);
    clockState.begin(true, millis());
}

void loop() {
    const uint32_t now = millis();
    wifiPortal.tick(now);
    clockState.tick(now);
    console.tick(now);
#ifdef GAUGE_EXPERIMENT_1158
    // This opt-in test uses an explicitly requested fixed time, not NTP time.
    if (!experimentStarted && wifiPortal.connected()) {
        experimentStarted = true;
        experimentStart = now;
        Serial.println("EXPERIMENT: fixed 11:58:00 for 300 seconds; 30s WIFI OFF (slow LED) / WIFI ON+traffic (fast LED); steady LED=reconnecting.");
    }
    experimentTraffic(now);
#endif
    if (static_cast<uint32_t>(now - lastDisplay) >= 1000) {
        lastDisplay = now;
        gauge::Fractions fractions{0, 0};
        std::tm local = {};
        const std::time_t epoch = std::time(nullptr);
        const bool valid = clockState.timeValid() && epoch != static_cast<std::time_t>(-1) &&
                           localtime_r(&epoch, &local) != nullptr;
        if (valid) {
            fractions = gauge::timeFractions(local.tm_hour, local.tm_min, local.tm_sec);
        }
#ifndef GAUGE_EXPERIMENT_1158
        fractions = console.overrides().apply(fractions);
#endif
#ifdef GAUGE_EXPERIMENT_1158
        const bool fixedTime = experimentStarted && !experimentFinished;
        if (fixedTime) fractions = gauge::timeFractions(11, 58, 0);
#endif
        if (outputs.ready() && !outputs.write(fractions)) {
            Serial.println("PWM update fault: both outputs disabled until restart.");
        }
        Serial.printf("Alive | uptime: %lu ms | time: %s | PWM: %s\n",
                      static_cast<unsigned long>(now), valid ? "valid" : "waiting",
                      outputs.ready() ? "ready" : "disabled");
        if (valid) {
            Serial.printf("Local time: %02d:%02d:%02d\n", local.tm_hour, local.tm_min, local.tm_sec);
        }
#ifdef GAUGE_EXPERIMENT_1158
        if (fixedTime) {
            Serial.printf("EXPERIMENT 11:58:00 | elapsed=%lu s | phase=%s | minute target=%lu readback=%lu | hour target=%lu readback=%lu | packets=%lu failed=%lu | RSSI=%d\n",
                static_cast<unsigned long>((now - experimentStart) / 1000),
                ((now - experimentStart) / 30000) % 2 ? "TRAFFIC" : "WIFI_OFF",
                static_cast<unsigned long>(gauge::duty(fractions.minutes, gauge::percentToDuty(settings::minutesFullScalePercent))),
                static_cast<unsigned long>(ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1)),
                static_cast<unsigned long>(gauge::duty(fractions.hours, gauge::percentToDuty(settings::hoursFullScalePercent))),
                static_cast<unsigned long>(ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0)),
                static_cast<unsigned long>(sentPackets), static_cast<unsigned long>(failedPackets), WiFi.RSSI());
            const uint32_t interval = lastTrafficLog ? now - lastTrafficLog : 1000;
            const uint32_t packets = sentPackets - lastLoggedPackets;
            Serial.printf("EXPERIMENT WIFI | mode=%s(%d) status=%d connected=%s RSSI=%d dBm | interval=%lu ms TXaccepted=%lu packets/%lu bytes rate=%lu B/s errors=%lu last_errno=%d | total_packets=%lu total_errors=%lu | UDP peer=%s:9 (no receiver acknowledgment)\n",
                WiFi.getMode() == WIFI_OFF ? "OFF" : WiFi.getMode() == WIFI_STA ? "STA" : "AP_STA",
                static_cast<int>(WiFi.getMode()), static_cast<int>(WiFi.status()),
                wifiPortal.connected() ? "yes" : "no", WiFi.RSSI(),
                static_cast<unsigned long>(interval), static_cast<unsigned long>(packets),
                static_cast<unsigned long>(packets * sizeof(experimentPayload)),
                static_cast<unsigned long>(packets * sizeof(experimentPayload) * 1000 / interval),
                static_cast<unsigned long>(failedPackets - lastLoggedFailures), lastSendError,
                static_cast<unsigned long>(sentPackets), static_cast<unsigned long>(failedPackets),
                WiFi.gatewayIP().toString().c_str());
            lastLoggedPackets = sentPackets; lastLoggedFailures = failedPackets; lastTrafficLog = now;
        }
#endif
    }
    delay(1);
}
#endif
