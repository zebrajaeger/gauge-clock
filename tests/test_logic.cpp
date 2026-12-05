#include "gauge_logic.h"
#include "network_clock.h"
#include "settings.h"

#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

struct Pwm : gauge::PwmDriver {
    bool init = true;
    int failChannel = -1;
    unsigned starts = 0, stops = 0;
    uint32_t values[2] = {};
    bool begin() override { ++starts; return init; }
    bool write(unsigned c, uint32_t v) override {
        values[c] = v;
        return static_cast<int>(c) != failChannel;
    }
    void stop() override { ++stops; values[0] = values[1] = 0; }
};

struct Network : gauge::NetworkDriver {
    bool managed = false;
    bool externallyManaged() override { return managed; }
    bool online = false, sync = false;
    unsigned connects = 0, disconnects = 0, ntps = 0;
    std::vector<gauge::ClockEvent> events;
    void connect() override { ++connects; }
    void disconnect() override { ++disconnects; }
    bool connected() override { return online; }
    void startNtp() override { ++ntps; }
    bool synchronized() override { return sync; }
    void report(gauge::ClockEvent e) override { events.push_back(e); }
};

int main() {
    using namespace gauge;
    assert(timeFractions(0, 0, 0).hours == 0);
    assert(timeFractions(12, 0, 0).hours == 0.5);
    auto f = timeFractions(12, 30, 0);
    assert(f.hours == 12.0 / 24 && f.minutes == 0.5);
    f = timeFractions(23, 59, 59);
    assert(f.hours == 23.0 / 24 && f.minutes == 3599.0 / 3600);
    // Every second of the day: hours hold exactly, minutes keep progressing.
    for (int h = 0; h < 24; ++h) {
        for (int m = 0; m < 60; ++m) {
            for (int s = 0; s < 60; ++s) {
                const auto point = timeFractions(h, m, s);
                assert(point.hours == h / 24.0);
                assert(point.minutes == (m * 60 + s) / 3600.0);
                assert(duty(point.hours, 43480) == duty(h / 24.0, 43480));
            }
        }
    }
    assert(timeFractions(12, 59, 59).hours == 12.0 / 24);
    assert(timeFractions(13, 0, 0).hours == 13.0 / 24);
    assert(timeFractions(13, 0, 0).minutes == 0);
    assert(timeFractions(0, 0, 0).minutes == 0);
    // Stateless mapping follows corrections without retaining the prior hour.
    assert(timeFractions(2, 45, 0).hours == timeFractions(2, 10, 0).hours);
    assert(timeFractions(3, 0, 0).hours == 3.0 / 24);
    assert(timeFractions(2, 0, 0).hours == 2.0 / 24);
    assert(timeFractions(19, 20, 0).hours == 19.0 / 24);
    const int invalid[][3] = {{-1, 0, 0}, {24, 0, 0}, {12, -1, 0},
                             {12, 60, 0}, {12, 0, -1}, {12, 0, 60}};
    for (const auto& input : invalid) {
        const auto point = timeFractions(input[0], input[1], input[2]);
        assert(point.hours == 0 && point.minutes == 0);
    }
    assert(timeFractions(1, 0, 0).minutes == 0);
    assert(timeFractions(24, 0, 0).hours == 0);
    assert(duty(0, 40000) == 0 && duty(.5, 40000) == 20000);
    assert(duty(1, 40000) == 40000 && duty(2, 40000) == 40000);
    assert(duty(-1, maxDuty) == 0);
    assert(duty(std::numeric_limits<double>::quiet_NaN(), maxDuty) == 0);
    assert(duty(std::numeric_limits<double>::infinity(), maxDuty) == 0);
    assert(duty(-std::numeric_limits<double>::infinity(), maxDuty) == 0);
    assert(duty(.5, maxDuty + 1) == 0);
    uint32_t previous = 0;
    for (unsigned i = 0; i <= 100000; ++i) {
        auto value = duty(i / 100000.0, maxDuty);
        assert(value >= previous && value <= maxDuty);
        previous = value;
    }
    assert(!validCalibration(-1, 3) && !validCalibration(3, 100));
    assert(validCalibration(maxFullScalePercent, maxFullScalePercent));
    assert(percentToDuty(3.125, 16) == 2048);
    assert(percentToDuty(3.125, 20) == 32768);
    assert(percentToDuty(3.94) == 41313);
    assert(percentToDuty(0) == 0 && percentToDuty(0.000001) == 0);
    assert(percentToDuty(maxFullScalePercent) == 80000);
    assert(percentToDuty(maxFullScalePercent, 16) == 5000);
    assert(percentToDuty(3, 0) == 0 && percentToDuty(3, 21) == 0);
    assert(percentToDuty(3, 64) == 0);
    assert(percentToDuty(settings::hoursFullScalePercent) == 41550);
    assert(percentToDuty(settings::minutesFullScalePercent) == 43102);
    const double invalidPercent[] = {-1, maxFullScalePercent + 0.000001,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()};
    for (double invalidValue : invalidPercent) {
        assert(percentToDuty(invalidValue) == 0);
        for (bool hoursInvalid : {false, true}) {
            Pwm rejected;
            Outputs rejectedOut(rejected);
            assert(!rejectedOut.begin(hoursInvalid ? invalidValue : 3,
                                      hoursInvalid ? 3 : invalidValue));
            assert(rejected.starts == 0 && !rejectedOut.ready());
            assert(rejectedOut.begin(3, 3));
            const auto starts = rejected.starts;
            assert(!rejectedOut.begin(hoursInvalid ? invalidValue : 3,
                                      hoursInvalid ? 3 : invalidValue));
            assert(rejected.starts == starts && !rejectedOut.ready());
            assert(rejected.values[0] == 0 && rejected.values[1] == 0);
        }
    }
    assert(duty(1.0, 43480) == 43480 && duty(1.0, 43102) == 43102);
    Pwm p;
    Outputs out(p);
    assert(!out.begin(-1, 3.125) && p.starts == 0);
    assert(out.begin(0, maxFullScalePercent));
    assert(out.write({1, 1}) && p.values[0] == 0 && p.values[1] == maxDuty);
    assert(out.begin(3.125f, 1.5625));
    assert(out.write({.5, 2}) && p.values[0] == 16384 && p.values[1] == 16384);
    p.failChannel = 1;
    assert(!out.write({1, 1}) && !out.ready());
    assert(p.values[0] == 0 && p.values[1] == 0);
    assert(!out.write({1, 1}));
    p.init = false;
    assert(!out.begin(3.125, 3.125) && !out.ready());

    Network n;
    NetworkClock clock(n);
    clock.begin(false, 0);
    clock.tick(100000);
    assert(n.connects == 0 && !clock.timeValid());
    clock.begin(true, 0);
    assert(n.connects == 1);
    clock.tick(14999);
    assert(n.disconnects == 0);
    clock.tick(15000);
    assert(n.disconnects == 1);
    clock.tick(44999);
    assert(n.connects == 1);
    clock.tick(45000);
    assert(n.connects == 2);
    n.online = true;
    clock.tick(45001);
    assert(n.ntps == 1 && !clock.timeValid());
    clock.tick(75001);
    assert(n.events.back() == ClockEvent::ntpTimeout && !clock.timeValid());
    n.sync = true;
    clock.tick(75002);
    assert(clock.timeValid());
    n.online = false;
    clock.tick(75003);
    assert(clock.timeValid());
    clock.tick(105003);
    assert(n.connects == 3 && clock.timeValid());
    n.online = true;
    clock.tick(105004);
    assert(n.ntps == 1);
    // Fresh boot state must not inherit a prior validity flag.
    n.sync = false;
    clock.begin(true, 0xfffffff0u);
    n.online = false;
    clock.tick(static_cast<uint32_t>(0xfffffff0u + 15000u));
    assert(!clock.timeValid() && n.disconnects == 2);
    assert(settings::ssid[0] == '\0');
    Network external;
    external.managed = true;
    NetworkClock managedClock(external);
    managedClock.begin(false, 0);
    managedClock.tick(60001);
    assert(external.connects == 0 && external.disconnects == 0 && !managedClock.timeValid());
    external.online = true;
    managedClock.tick(60002);
    assert(external.ntps == 1);
    external.sync = true;
    managedClock.tick(60003);
    external.online = false;
    managedClock.tick(60004);
    assert(managedClock.timeValid() && external.connects == 0 && external.disconnects == 0);
    std::cout << "PASS: time mapping, 100001 monotonic duty points, bounds, calibration, PWM fault latch, network/NTP states, timeouts and millis rollover.\n";
}
