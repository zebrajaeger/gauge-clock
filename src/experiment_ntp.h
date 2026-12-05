#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <ctime>
#include <esp_sntp.h>
#include "credential_store.h"
#include "esp_pwm.h"
#include "settings.h"

namespace {
EspPwm ntpPwm;
gauge::Outputs ntpOutputs(ntpPwm);
std::atomic<bool> ntpConfirmed{false};
bool ntpStarted = false, ntpStopped = false, ntpWifiStarted = false;
uint32_t ntpTestStart = 0;
portal::Credentials ntpCredentials;
void testTimeSync(struct timeval*) { ntpConfirmed.store(true); }
void stopNtpTest() {
    ntpPwm.stop();
    if (ntpStarted) esp_sntp_stop();
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_OFF);
    ntpCredentials.clear();
    digitalWrite(2, LOW);
    ntpStopped = true;
}
}

void setup() {
    ntpPwm.stop();
    pinMode(2, OUTPUT);
    digitalWrite(2, LOW);
    Serial.begin(115200);
    WiFi.persistent(false);
    const bool radioOff = WiFi.mode(WIFI_OFF);
    CredentialStore store;
    ntpCredentials = portal::choose(store.load(), {settings::ssid, settings::password});
    if (!radioOff || WiFi.getMode() != WIFI_OFF || !ntpCredentials.valid() ||
        !ntpOutputs.begin(settings::hoursFullScalePercent, settings::minutesFullScalePercent) ||
        !ntpOutputs.write(gauge::timeFractions(11, 58, 0))) {
        ntpPwm.stop(); ntpStopped = true;
        ntpCredentials.clear();
        Serial.println("NTP TEST fault: credentials or PWM invalid; outputs stopped.");
        return;
    }
    Serial.println("STAGED NTP TEST: fixed 11:58 set ONCE before WiFi; 0..15s radio OFF (single flash), 15..30s WiFi (double flash), >=30s NTP if connected (fast blink), synchronized=steady LED. No time-driven pointer changes. Stop after 300s.");
    Serial.flush();
    ntpTestStart = millis();
}

void loop() {
    const uint32_t now = millis();
    const uint32_t elapsed = now - ntpTestStart;
    if (!ntpStopped && elapsed >= 300000) stopNtpTest();
    if (!ntpStopped) {
        if (elapsed >= 15000 && !ntpWifiStarted) {
            WiFi.mode(WIFI_STA);
            WiFi.setAutoReconnect(true);
            WiFi.begin(ntpCredentials.ssid.c_str(), ntpCredentials.password.c_str());
            ntpCredentials.clear();
            ntpWifiStarted = true;
        }
        const bool connected = ntpWifiStarted && WiFi.status() == WL_CONNECTED &&
                               static_cast<uint32_t>(WiFi.localIP()) != 0;
        if (elapsed >= 30000 && connected && !ntpStarted) {
            sntp_set_time_sync_notification_cb(testTimeSync);
            configTzTime(settings::timezone, settings::ntpServer);
            ntpStarted = true;
        }
        const uint32_t beat = elapsed % 1000;
        const bool led = !ntpWifiStarted ? beat < 120 :
                         !ntpStarted ? (beat < 120 || (beat >= 250 && beat < 370)) :
                         ntpConfirmed.load() ? true : elapsed % 200 < 100;
        digitalWrite(2, led ? HIGH : LOW);
    }
    delay(1);
}
