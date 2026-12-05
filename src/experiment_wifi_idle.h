#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "credential_store.h"
#include "esp_pwm.h"
#include "settings.h"
#ifdef GAUGE_EXPERIMENT_HTTP
#include <NetworkClient.h>
namespace {
NetworkClient trafficClient;
uint32_t httpStart = 0, httpLastRequest = 0, httpRequestStart = 0;
bool httpStarted = false, httpRequestActive = false;
uint32_t httpRequests = 0, httpBytes = 0;
void httpTraffic(uint32_t now, bool load, bool connected) {
    if (!load || !connected) {
        trafficClient.stop(); httpRequestActive = false; return;
    }
    if (httpRequestActive) {
        uint8_t buffer[512];
        // Bounded receive work, so D2 animation remains responsive.
        for (unsigned i = 0; i < 8 && trafficClient.available(); ++i) {
            const int count = trafficClient.read(buffer, sizeof(buffer));
            if (count > 0) httpBytes += count;
        }
        if (!trafficClient.connected() && !trafficClient.available()) {
            trafficClient.stop(); httpRequestActive = false;
        } else if (now - httpRequestStart >= 1500) {
            trafficClient.stop(); httpRequestActive = false;
        }
    }
    // Max 4 requests/sec x 16 KiB, with one outstanding request only.
    if (!httpRequestActive && now - httpLastRequest >= 250) {
        httpLastRequest = now;
        if (trafficClient.connect(IPAddress(192, 168, 178, 22), 8766, 100)) {
            trafficClient.setTimeout(20);
            trafficClient.print("GET /load HTTP/1.1\r\nHost: 192.168.178.22:8766\r\nConnection: close\r\n\r\n");
            httpRequestActive = true; httpRequestStart = now; ++httpRequests;
        }
    }
}
}
#endif

namespace {
EspPwm idlePwm;
gauge::Outputs idleOutputs(idlePwm);
uint32_t idleStart = 0;
bool idleStopped = false;
bool idleAddressReported = false;
#ifdef GAUGE_EXPERIMENT_CPU
volatile uint32_t cpuExperimentResult = 1;
uint32_t cpuLoadStart = 0;
bool cpuLoadStarted = false;
#endif
}

void setup() {
    idlePwm.stop();
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);
    Serial.begin(115200);
    idleStart = millis();
    if (!idleOutputs.begin(settings::hoursFullScalePercent, settings::minutesFullScalePercent) ||
        !idleOutputs.write(gauge::timeFractions(11, 58, 0))) {
        idlePwm.stop(); idleStopped = true;
        Serial.println("WIFI IDLE TEST fault: PWM disabled.");
        return;
    }
    CredentialStore store;
    auto credentials = portal::choose(store.load(), {settings::ssid, settings::password});
    if (!credentials.valid()) {
        idlePwm.stop(); idleStopped = true;
        Serial.println("WIFI IDLE TEST fault: no valid credentials; outputs stopped.");
        return;
    }
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(credentials.ssid.c_str(), credentials.password.c_str());
    credentials.clear();
#if defined(GAUGE_EXPERIMENT_HTTP)
    Serial.println("HTTP TEST: fixed 11:58, PWM once, WiFi stays connected; slow LED=idle, fast=HTTP download, steady=disconnected; 60s phases, 300s total.");
#elif defined(GAUGE_EXPERIMENT_CPU)
    Serial.println("CPU TEST: fixed 11:58, PWM once, WiFi stays connected. After connection: 60s baseline slow LED / 60s CPU load fast LED; steady LED=disconnected; 300s limit.");
#else
    Serial.println("WIFI IDLE TEST: fixed 11:58, PWM written once; no portal/NTP/test traffic or ongoing UART. Slow LED=connected, fast=connecting. Stop all after 300s.");
#endif
    Serial.flush();
}

void loop() {
    const uint32_t elapsed = millis() - idleStart;
    bool timeout = elapsed >= 300000;
#ifdef GAUGE_EXPERIMENT_HTTP
    timeout = httpStarted ? millis() - httpStart >= 300000 : elapsed >= 30000;
#endif
#ifdef GAUGE_EXPERIMENT_CPU
    // Give connection up to 30s; then measure a full five-minute comparison.
    timeout = cpuLoadStarted ? millis() - cpuLoadStart >= 300000 : elapsed >= 30000;
#endif
    if (!idleStopped && timeout) {
#ifdef GAUGE_EXPERIMENT_HTTP
        trafficClient.stop();
#endif
        idlePwm.stop();
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        WiFi.mode(WIFI_OFF);
        digitalWrite(2, LOW);
        idleStopped = true;
    }
    if (!idleStopped) {
        const bool connected = WiFi.status() == WL_CONNECTED && static_cast<uint32_t>(WiFi.localIP()) != 0;
        if (connected && !idleAddressReported) {
            Serial.printf("WIFI IDLE TEST connected | IP=%s | RSSI=%d dBm | mode=%d\n",
                          WiFi.localIP().toString().c_str(), WiFi.RSSI(), static_cast<int>(WiFi.getMode()));
            Serial.flush();
            idleAddressReported = true;
        }
#if defined(GAUGE_EXPERIMENT_HTTP)
        if (connected && !httpStarted) {
            httpStarted = true; httpStart = millis();
            Serial.println("HTTP TEST started: PC server records actual requests; no further UART logs during comparison.");
            Serial.flush();
        }
        const uint32_t phaseTime = millis() - httpStart;
        const bool load = httpStarted && (phaseTime / 60000) % 2 == 1;
        digitalWrite(2, !connected ? HIGH : load ? (phaseTime % 200 < 100 ? HIGH : LOW)
                                               : (phaseTime % 1000 < 150 ? HIGH : LOW));
        httpTraffic(millis(), load, connected);
#elif defined(GAUGE_EXPERIMENT_CPU)
        if (connected && !cpuLoadStarted) {
            cpuLoadStarted = true;
            cpuLoadStart = millis();
            Serial.printf("CPU TEST started | loop core=%d | load=8ms arithmetic then >=2ms yield | no duty updates\n", xPortGetCoreID());
            Serial.flush();
        }
        const uint32_t phaseTime = millis() - cpuLoadStart;
        const bool load = cpuLoadStarted && (phaseTime / 60000) % 2 == 1;
        digitalWrite(2, !connected ? HIGH : load ? (phaseTime % 200 < 100 ? HIGH : LOW)
                                                        : (phaseTime % 1000 < 150 ? HIGH : LOW));
        if (load) {
            // No GPIO, PWM, heap allocation or UART access in the load block.
            // Approximately 80% busy budget on the loop core, not measured total CPU utilization.
            const uint32_t start = micros();
            uint32_t value = cpuExperimentResult;
            do {
                for (unsigned i = 0; i < 64; ++i) {
                    value ^= value << 13;
                    value ^= value >> 17;
                    value ^= value << 5;
                }
            } while (static_cast<uint32_t>(micros() - start) < 8000);
            cpuExperimentResult = value;
            delay(2); // Keep scheduler/watchdogs and network tasks serviced.
        }
#else
        digitalWrite(2, connected ? (elapsed % 1000 < 150 ? HIGH : LOW)
                                 : (elapsed % 200 < 100 ? HIGH : LOW));
#endif
    }
    delay(1);
}
