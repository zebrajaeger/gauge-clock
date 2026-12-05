#include "esp_pwm.h"
#include "settings.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <cassert>
#include <iostream>

int failure = 0;
int levels[40] = {};
int detached[40] = {};
int stops = 0, pauses = 0, updates = 0;
int gpio_reset_pin(int pin) { ++detached[pin]; return 0; }
int gpio_set_level(int pin, int value) { levels[pin] = value; return 0; }
int gpio_set_direction(int, int) { return 0; }
int ledc_timer_config(const ledc_timer_config_t* c) {
    assert(c->speed_mode == LEDC_HIGH_SPEED_MODE && c->duty_resolution == gauge::pwmResolutionBits);
    assert(c->freq_hz == 50 && c->clk_cfg == LEDC_USE_APB_CLK);
    return failure == 1 ? -1 : 0;
}
uint32_t ledc_get_freq(int, int) { return failure == 2 ? 49 : 50; }
int ledc_channel_config(const ledc_channel_config_t* c) {
    assert(c->gpio_num == (c->channel == 0 ? settings::hoursPin : settings::minutesPin));
    assert(c->duty == 0 && c->hpoint == 0);
    return failure == 3 && c->channel == 1 ? -1 : 0;
}
int ledc_set_duty(int, int channel, uint32_t value) {
    assert(value <= gauge::maxDuty);
    return failure == 4 && channel == 1 ? -1 : 0;
}
int ledc_update_duty(int, int channel) {
    ++updates;
    return failure == 5 && channel == 1 ? -1 : 0;
}
int ledc_stop(int, int, uint32_t idle) { assert(idle == 0); ++stops; return 0; }
int ledc_timer_pause(int, int) { ++pauses; return 0; }
int ledc_timer_rst(int, int) { return 0; }

int main() {
    for (int fault = 0; fault <= 5; ++fault) {
        failure = fault;
        EspPwm driver;
        driver.stop();
        assert(detached[settings::hoursPin] > 0 && detached[settings::minutesPin] > 0);
        gauge::Outputs outputs(driver);
        bool initialized = outputs.begin(3.94, 3.125);
        assert(initialized == (fault == 0 || fault == 4 || fault == 5));
        if (initialized) {
            const int before = updates;
            assert(outputs.write({1, 1}) == (fault == 0));
            assert(updates - before == (fault == 4 ? 1 : 2));
            assert(!driver.write(0, gauge::maxDuty + 1));
        }
        driver.stop();
        assert(levels[settings::hoursPin] == 0 && levels[settings::minutesPin] == 0);
        assert(detached[settings::hoursPin] > 0 && detached[settings::minutesPin] > 0);
        for (int pin = 0; pin < 40; ++pin) {
            if (pin != settings::hoursPin && pin != settings::minutesPin) assert(detached[pin] == 0);
        }
    }
    assert(stops > 0 && pauses > 0);
    std::cout << "PASS: actual ESP PWM adapter config, frequency check, partial init and write failure cleanup with IDF/GPIO doubles.\n";
}
