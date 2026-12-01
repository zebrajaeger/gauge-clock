#pragma once

#include <cmath>
#include <cstdint>

namespace gauge {
// User-selected calibration ceiling, not an electrical current protection.
constexpr uint32_t maxDuty = 80000;
constexpr int hoursPin = 25;
constexpr int minutesPin = 26;

inline bool validCalibration(long long hours, long long minutes) {
    return hours >= 0 && hours <= maxDuty && minutes >= 0 && minutes <= maxDuty;
}

inline uint32_t duty(double fraction, uint32_t fullScale) {
    if (!std::isfinite(fraction) || fraction <= 0 || fullScale > maxDuty) {
        return 0;
    }
    if (fraction >= 1) {
        return fullScale;
    }
    return static_cast<uint32_t>(fraction * fullScale);
}

struct Fractions {
    double hours;
    double minutes;
};

inline Fractions timeFractions(int hours, int minutes, int seconds) {
    if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59 || seconds < 0 || seconds > 59) {
        return {0, 0};
    }
    return {hours / 24.0,
            (minutes * 60 + seconds) / 3600.0};
}

class PwmDriver {
public:
    virtual ~PwmDriver() = default;
    virtual bool begin() = 0;
    virtual bool write(unsigned channel, uint32_t value) = 0;
    virtual void stop() = 0;
};

class Outputs {
public:
    explicit Outputs(PwmDriver& driver) : driver_(driver) {}

    bool begin(long long hours, long long minutes) {
        driver_.stop();
        ready_ = false;
        if (!validCalibration(hours, minutes)) {
            return false;
        }
        hours_ = static_cast<uint32_t>(hours);
        minutes_ = static_cast<uint32_t>(minutes);
        ready_ = driver_.begin();
        if (!ready_) {
            driver_.stop();
        }
        return ready_;
    }

    bool write(Fractions values) {
        if (!ready_) {
            return false;
        }
        if (!driver_.write(0, duty(values.hours, hours_)) ||
            !driver_.write(1, duty(values.minutes, minutes_))) {
            ready_ = false;
            driver_.stop();
            return false;
        }
        return true;
    }

    bool ready() const { return ready_; }

private:
    PwmDriver& driver_;
    uint32_t hours_ = 0;
    uint32_t minutes_ = 0;
    bool ready_ = false;
};
}  // namespace gauge
