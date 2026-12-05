#pragma once

// A test build may explicitly select an isolated, non-secret configuration.
#if defined(GAUGE_CONFIG_HEADER)
#include GAUGE_CONFIG_HEADER
#elif __has_include("config.h")
#include "config.h"
#endif

#ifndef GAUGE_WIFI_SSID
#define GAUGE_WIFI_SSID ""
#endif
#ifndef GAUGE_WIFI_PASSWORD
#define GAUGE_WIFI_PASSWORD ""
#endif
#ifndef GAUGE_NTP_SERVER
#define GAUGE_NTP_SERVER "pool.ntp.org"
#endif
#ifndef GAUGE_TIMEZONE
#define GAUGE_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif
#if defined(GAUGE_HOURS_FULL_SCALE) || defined(GAUGE_MINUTES_FULL_SCALE)
#error "Migrate GAUGE_*_FULL_SCALE ticks to GAUGE_*_FULL_SCALE_PERCENT: oldTicks * 100.0 / 1048576.0"
#endif
#ifndef GAUGE_HOURS_FULL_SCALE_PERCENT
#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.94
#endif
#ifndef GAUGE_MINUTES_FULL_SCALE_PERCENT
#define GAUGE_MINUTES_FULL_SCALE_PERCENT 3.94
#endif

#ifndef GAUGE_HOURS_PIN
#define GAUGE_HOURS_PIN 26
#endif
#ifndef GAUGE_MINUTES_PIN
#define GAUGE_MINUTES_PIN 27
#endif

namespace settings {
constexpr int hoursPin = GAUGE_HOURS_PIN;
constexpr int minutesPin = GAUGE_MINUTES_PIN;
// Excludes flash, input-only, boot strapping, UART0 and D2 pins.
constexpr bool validOutputPin(int pin) {
    return pin == 4 || pin == 13 || pin == 14 || pin == 16 || pin == 17 ||
           pin == 18 || pin == 19 || pin == 21 || pin == 22 || pin == 23 ||
           pin == 25 || pin == 26 || pin == 27 || pin == 32 || pin == 33;
}
static_assert(validOutputPin(hoursPin), "GAUGE_HOURS_PIN: unsupported gauge output GPIO");
static_assert(validOutputPin(minutesPin), "GAUGE_MINUTES_PIN: unsupported gauge output GPIO");
static_assert(hoursPin != minutesPin, "Gauge output GPIO pins must be different");
constexpr const char* ssid = GAUGE_WIFI_SSID;
constexpr const char* password = GAUGE_WIFI_PASSWORD;
constexpr const char* ntpServer = GAUGE_NTP_SERVER;
constexpr const char* timezone = GAUGE_TIMEZONE;
// Percent duty, not a normalized fraction or timer ticks.
constexpr double hoursFullScalePercent = GAUGE_HOURS_FULL_SCALE_PERCENT;
constexpr double minutesFullScalePercent = GAUGE_MINUTES_FULL_SCALE_PERCENT;
}  // namespace settings
