#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "esp_pwm.h"
#include "settings.h"

namespace {
EspPwm rampPwm;
gauge::Outputs rampOutputs(rampPwm);
uint32_t rampStart = 0;
uint32_t rampLastSecond = 0;
bool rampStopped = false;

gauge::Fractions rampValues(unsigned seconds) {
    // One triangular cycle takes 120s; minute channel only, never above
    // calibrated full scale. Exactly 50% at t=0/120 and 100% at t=60.
    auto values = gauge::timeFractions(11, 58, 0);
    const unsigned position = seconds % 120;
    const unsigned step = position <= 60 ? position : 120 - position;
    values.minutes = 0.5 + step / 120.0;
    return values;
}
}

void setup() {
    rampPwm.stop();
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);
    Serial.begin(115200);
    WiFi.persistent(false);
    const bool off = WiFi.mode(WIFI_OFF);
    if (!off || WiFi.getMode() != WIFI_OFF ||
        !rampOutputs.begin(settings::hoursFullScalePercent, settings::minutesFullScalePercent) ||
        !rampOutputs.write(rampValues(0))) {
        rampPwm.stop(); rampStopped = true;
        Serial.println("RAMP TEST fault: outputs stopped.");
        return;
    }
    Serial.println("RAMP TEST: WiFi OFF; 20bit/50Hz; fast LED=50..100 percent in 60s; slow LED=100..50 percent in 60s; updates each second, no jumps at reversal, calibrated duty cap retained; stop after 300s.");
    Serial.flush();
    rampStart = millis();
}

void loop() {
    const uint32_t elapsed = millis() - rampStart;
    if (!rampStopped && (elapsed >= 300000 || WiFi.getMode() != WIFI_OFF)) {
        rampPwm.stop(); digitalWrite(2, LOW); rampStopped = true;
    }
    if (!rampStopped) {
        const uint32_t second = elapsed / 1000;
        const bool rising = (elapsed / 60000) % 2 == 0;
        digitalWrite(2, rising ? (elapsed % 200 < 100 ? HIGH : LOW)
                              : (elapsed % 1000 < 150 ? HIGH : LOW));
        if (second != rampLastSecond) {
            rampLastSecond = second;
            if (!rampOutputs.write(rampValues(second))) {
                rampPwm.stop(); digitalWrite(2, LOW); rampStopped = true;
            }
        }
    }
    delay(1);
}
