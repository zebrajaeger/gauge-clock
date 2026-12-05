#include "esp_pwm.h"
#include "settings.h"

#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_err.h>
#include <cstdio>

namespace {
constexpr ledc_mode_t mode = LEDC_HIGH_SPEED_MODE;
constexpr ledc_timer_t timer = LEDC_TIMER_0;
constexpr int pins[] = {settings::hoursPin, settings::minutesPin};
}

bool EspPwm::begin() {
    ledc_timer_config_t config = {};
    config.speed_mode = mode;
    config.duty_resolution = static_cast<decltype(config.duty_resolution)>(gauge::pwmResolutionBits);
    config.timer_num = timer;
    config.freq_hz = 50;
    config.clk_cfg = LEDC_USE_APB_CLK;
    if (ledc_timer_config(&config) != ESP_OK) {
        return false;
    }
    timerActive_ = true;
    if (ledc_get_freq(mode, timer) != 50) {
        return false;
    }
    for (unsigned i = 0; i < 2; ++i) {
        ledc_channel_config_t channel = {};
        channel.gpio_num = pins[i];
        channel.speed_mode = mode;
        channel.channel = static_cast<ledc_channel_t>(i);
        channel.intr_type = LEDC_INTR_DISABLE;
        channel.timer_sel = timer;
        channel.duty = 0;
        channel.hpoint = 0;
        // Also stop a channel if configuration failed after partially routing it.
        channels_[i] = true;
        if (ledc_channel_config(&channel) != ESP_OK) {
            return false;
        }
    }
    return true;
}

bool EspPwm::write(unsigned channel, uint32_t value) {
    if (channel >= 2 || !channels_[channel] || value > gauge::maxDuty) {
        return false;
    }
    // Only loop() writes these channels. The thread-safe combined API requires
    // an installed fade service even for fixed duty; we deliberately use no fades.
    const auto ledcChannel = static_cast<ledc_channel_t>(channel);
    const esp_err_t setResult = ledc_set_duty(mode, ledcChannel, value);
    if (setResult != ESP_OK) {
        std::printf("PWM channel %u: ledc_set_duty failed: %s\n", channel, esp_err_to_name(setResult));
        return false;
    }
    const esp_err_t updateResult = ledc_update_duty(mode, ledcChannel);
    if (updateResult != ESP_OK) {
        std::printf("PWM channel %u: ledc_update_duty failed: %s\n", channel, esp_err_to_name(updateResult));
        return false;
    }
    return true;
}

void EspPwm::stop() {
    for (unsigned i = 0; i < 2; ++i) {
        if (channels_[i]) {
            ledc_stop(mode, static_cast<ledc_channel_t>(i), 0);
            channels_[i] = false;
        }
        // Detach the peripheral matrix even if LEDC stop failed.
        gpio_reset_pin(static_cast<gpio_num_t>(pins[i]));
        gpio_set_level(static_cast<gpio_num_t>(pins[i]), 0);
        gpio_set_direction(static_cast<gpio_num_t>(pins[i]), GPIO_MODE_OUTPUT);
    }
    if (timerActive_) {
        ledc_timer_pause(mode, timer);
        ledc_timer_rst(mode, timer);
        timerActive_ = false;
    }
}
