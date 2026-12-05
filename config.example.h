#pragma once

// Copy to config.h in the project root. Never commit real credentials.
#define GAUGE_WIFI_SSID ""
#define GAUGE_WIFI_PASSWORD ""
#define GAUGE_NTP_SERVER "pool.ntp.org"
// Europe/Berlin, including daylight saving time (POSIX TZ syntax).
#define GAUGE_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
// ESP32 GPIO numbers, NOT physical header positions or LEDC channels.
// For the former wiring explicitly use hours=25, minutes=26.
#define GAUGE_HOURS_PIN 26
#define GAUGE_MINUTES_PIN 27
// Full-scale PWM duty in percent (3.94 means 3.94%, not a fraction).
// Converted from 41550 / 43102 ticks at 20 bits; independent of timer resolution.
// Experimental calibration, NOT hardware current protection. Lower to calibrate.
#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.96251678466796875
#define GAUGE_MINUTES_FULL_SCALE_PERCENT 4.11052703857421875
