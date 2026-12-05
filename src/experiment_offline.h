#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <driver/ledc.h>
#include "esp_pwm.h"
#include "settings.h"

namespace {
EspPwm offlinePwm;
gauge::Outputs offlineOutputs(offlinePwm);
uint32_t offlineStart = 0, offlineLastLog = 0;
bool offlineComplete = false;
uint32_t offlineWrites = 0;
int offlinePhase = -1;
}

void setup() {
    offlinePwm.stop();
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);
    Serial.begin(115200);
    // Never call WiFi.begin/mode(STA)/portal/NTP; no radio-on startup phase.
    WiFi.persistent(false);
    const bool off = WiFi.mode(WIFI_OFF);
    Serial.printf("OFFLINE TEST: WiFi OFF result=%s mode=%d; no network services initialized.\n",
                  off ? "ok" : "failed", static_cast<int>(WiFi.getMode()));
    offlineStart = millis();
    if (!off || WiFi.getMode() != WIFI_OFF ||
        !offlineOutputs.begin(settings::hoursFullScalePercent, settings::minutesFullScalePercent) ||
        !offlineOutputs.write(gauge::timeFractions(11, 58, 0))) {
        offlinePwm.stop();
        offlineComplete = true;
        Serial.println("OFFLINE TEST fault: outputs stopped.");
    } else {
        offlineWrites = 1;
#ifdef GAUGE_EXPERIMENT_UART
        Serial.println("UART TEST: fixed 11:58:00 for 300s; WiFi OFF; PWM written once; 60s SILENT (slow LED) / 60s LOGGING (fast LED); then outputs zero.");
#else
        Serial.println("OFFLINE TEST: fixed 11:58:00 for 300s; WiFi always OFF; 60s HOLD (slow LED) / 60s REWRITE each second (fast LED); then outputs zero and LED off.");
#endif
    }
}

void loop() {
    const uint32_t now = millis();
    if (!offlineComplete && (now - offlineStart >= 300000 || WiFi.getMode() != WIFI_OFF)) {
        offlinePwm.stop();
        offlineComplete = true;
        digitalWrite(2, LOW);
        Serial.println("OFFLINE TEST ended: outputs zero, no automatic WiFi restart.");
    }
    if (!offlineComplete) {
        const uint32_t elapsed = now - offlineStart;
        const bool rewrite = (elapsed / 60000) % 2 == 1;
        digitalWrite(2, rewrite ? (elapsed % 200 < 100 ? HIGH : LOW)
                               : (elapsed % 1000 < 150 ? HIGH : LOW));
    }
    if (now - offlineLastLog >= 1000) {
        offlineLastLog = now;
        const int phase = ((now - offlineStart) / 60000) % 2;
#ifdef GAUGE_EXPERIMENT_UART
        if (!offlineComplete) {
            // Perform the same register reads and string formatting in BOTH phases.
            // Only transmitting the prepared buffer differs. No duty updates.
            char message[1024];
            const int count = snprintf(message, sizeof(message),
                "UART TEST 11:58:00 | elapsed=%lu s | phase=%s | WiFi mode=%d | PWM writes=%lu | minute target=%lu readback=%lu | hour target=%lu readback=%lu\n"
                "UART TEST NETWORK | WiFi OFF since boot | connected=no | RSSI=0 | packets=0 bytes=0 errors=0 | portal=disabled NTP=disabled | PWM=20bit/50Hz\n"
                "UART TEST STATUS | fixed clock, unchanged calibration and duty | comparison: identical formatting/register reads in silent phase, UART transmission only in logging phase\n",
                static_cast<unsigned long>((now - offlineStart) / 1000), phase ? "LOGGING" : "SILENT",
                static_cast<int>(WiFi.getMode()), static_cast<unsigned long>(offlineWrites),
                static_cast<unsigned long>(gauge::duty(58.0 / 60, gauge::percentToDuty(settings::minutesFullScalePercent))),
                static_cast<unsigned long>(ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1)),
                static_cast<unsigned long>(gauge::duty((11 * 60.0 + 58) / 1440, gauge::percentToDuty(settings::hoursFullScalePercent))),
                static_cast<unsigned long>(ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0)));
            if (phase && count > 0 && static_cast<size_t>(count) < sizeof(message)) {
                Serial.write(reinterpret_cast<const uint8_t*>(message), static_cast<size_t>(count));
            }
        }
#else
        if (!offlineComplete && phase != offlinePhase) {
            offlinePhase = phase;
            Serial.printf("OFFLINE PHASE: %s | elapsed=%lu s | WiFi remains OFF\n",
                          phase ? "REWRITE identical duty each second" : "HOLD no duty writes",
                          static_cast<unsigned long>((now - offlineStart) / 1000));
        }
        if (!offlineComplete && phase == 1) {
            if (!offlineOutputs.write(gauge::timeFractions(11, 58, 0))) {
                offlinePwm.stop(); offlineComplete = true; digitalWrite(2, LOW);
                Serial.println("OFFLINE TEST fault: rewrite failed, outputs stopped.");
            } else ++offlineWrites;
        }
        Serial.printf("OFFLINE TEST | elapsed=%lu s | mode=%d | phase=%s | writes=%lu | traffic=0 | minute target=%lu readback=%lu | hour target=%lu readback=%lu\n",
            static_cast<unsigned long>((now - offlineStart) / 1000), static_cast<int>(WiFi.getMode()),
            offlineComplete ? "STOPPED" : phase ? "REWRITE" : "HOLD",
            static_cast<unsigned long>(offlineWrites),
            static_cast<unsigned long>(offlineComplete ? 0 : gauge::duty(58.0 / 60, gauge::percentToDuty(settings::minutesFullScalePercent))),
            static_cast<unsigned long>(offlineComplete ? 0 : ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1)),
            static_cast<unsigned long>(offlineComplete ? 0 : gauge::duty((11 * 60.0 + 58) / 1440, gauge::percentToDuty(settings::hoursFullScalePercent))),
            static_cast<unsigned long>(offlineComplete ? 0 : ledc_get_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0)));
#endif
    }
    delay(1);
}
