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
#ifndef GAUGE_HOURS_FULL_SCALE
#define GAUGE_HOURS_FULL_SCALE 41306
#endif
#ifndef GAUGE_MINUTES_FULL_SCALE
#define GAUGE_MINUTES_FULL_SCALE 41306
#endif

namespace settings {
constexpr const char* ssid = GAUGE_WIFI_SSID;
constexpr const char* password = GAUGE_WIFI_PASSWORD;
constexpr const char* ntpServer = GAUGE_NTP_SERVER;
constexpr const char* timezone = GAUGE_TIMEZONE;
// Signed values allow rejecting negative calibration rather than wrapping it.
constexpr long long hoursFullScale = GAUGE_HOURS_FULL_SCALE;
constexpr long long minutesFullScale = GAUGE_MINUTES_FULL_SCALE;
}  // namespace settings
