#pragma once

// Copy to config.h in the project root. Never commit real credentials.
#define GAUGE_WIFI_SSID ""
#define GAUGE_WIFI_PASSWORD ""
#define GAUGE_NTP_SERVER "pool.ntp.org"
// Europe/Berlin, including daylight saving time (POSIX TZ syntax).
#define GAUGE_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
// Experimental nominal limits, NOT hardware current protection. Lower to calibrate.
#define GAUGE_HOURS_FULL_SCALE 41306
#define GAUGE_MINUTES_FULL_SCALE 41306
