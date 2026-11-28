#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <ctime>
#include <esp_sntp.h>

#include "esp_pwm.h"
#include "network_clock.h"
#include "settings.h"
#include "wifi_portal.h"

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
uint32_t lastDisplay = 0;
}

void setup() {
    pwm.stop();
    Serial.begin(115200);
    Serial.println("\033[32mGauge Clock: ESP32 DevKit V1 ready.\033[0m");
    if (!outputs.begin(settings::hoursFullScale, settings::minutesFullScale)) {
        Serial.println("PWM fault or invalid calibration: both outputs disabled. No fallback.");
    } else {
        Serial.println("PWM: GPIO25/26, APB, 20 bit, nominal 50 Hz, duty initially zero.");
    }
    wifiPortal.begin(settings::ssid, settings::password);
    clockState.begin(true, millis());
}

void loop() {
    const uint32_t now = millis();
    wifiPortal.tick(now);
    clockState.tick(now);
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
        if (outputs.ready() && !outputs.write(fractions)) {
            Serial.println("PWM update fault: both outputs disabled until restart.");
        }
        Serial.printf("Alive | uptime: %lu ms | time: %s | PWM: %s\n",
                      static_cast<unsigned long>(now), valid ? "valid" : "waiting",
                      outputs.ready() ? "ready" : "disabled");
        if (valid) {
            Serial.printf("Local time: %02d:%02d:%02d\n", local.tm_hour, local.tm_min, local.tm_sec);
        }
    }
    delay(1);
}
