#pragma once

#include <cmath>
#include <cstdint>

namespace gauge {
// Shared by the conversion and the classic ESP32 LEDC adapter.
constexpr unsigned pwmResolutionBits = 20;
constexpr bool validResolution(unsigned bits) { return bits >= 1 && bits <= 20; }
static_assert(validResolution(pwmResolutionBits), "Unsupported ESP32 PWM resolution");
// User-selected calibration ceiling, not an electrical current protection.
constexpr double maxFullScalePercent = 7.62939453125;

constexpr bool validPercent(double percent) {
    // Both comparisons together also reject NaN and either infinity.
    return percent >= 0 && percent <= maxFullScalePercent;
}

constexpr uint32_t percentToDuty(double percent, unsigned bits = pwmResolutionBits) {
    if (!validPercent(percent) || !validResolution(bits)) {
        return 0;
    }
    // LEDC has 2^N period ticks. Positive integer conversion rounds down.
    return static_cast<uint32_t>((percent / 100.0) * (uint64_t{1} << bits));
}

constexpr uint32_t maxDuty = percentToDuty(maxFullScalePercent);
static_assert(maxDuty < (uint64_t{1} << pwmResolutionBits), "Duty exceeds LEDC register");

inline bool validCalibration(double hours, double minutes) {
    return validPercent(hours) && validPercent(minutes);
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

    bool begin(double hours, double minutes) {
        driver_.stop();
        ready_ = false;
        if (!validCalibration(hours, minutes)) {
            return false;
        }
        hours_ = percentToDuty(hours);
        minutes_ = percentToDuty(minutes);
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
