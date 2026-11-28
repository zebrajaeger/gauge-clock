#pragma once
#include <cstdint>
using ledc_mode_t = int;
using ledc_timer_t = int;
using ledc_channel_t = int;
constexpr int LEDC_HIGH_SPEED_MODE = 0, LEDC_TIMER_0 = 0, LEDC_TIMER_20_BIT = 20;
constexpr int LEDC_USE_APB_CLK = 1, LEDC_INTR_DISABLE = 0, ESP_OK = 0;
struct ledc_timer_config_t {
    int speed_mode, duty_resolution, timer_num, freq_hz, clk_cfg;
};
struct ledc_channel_config_t {
    int gpio_num, speed_mode, channel, intr_type, timer_sel;
    uint32_t duty, hpoint;
};
int ledc_timer_config(const ledc_timer_config_t*);
uint32_t ledc_get_freq(ledc_mode_t, ledc_timer_t);
int ledc_channel_config(const ledc_channel_config_t*);
int ledc_set_duty(ledc_mode_t, ledc_channel_t, uint32_t);
int ledc_update_duty(ledc_mode_t, ledc_channel_t);
int ledc_stop(ledc_mode_t, ledc_channel_t, uint32_t);
int ledc_timer_pause(ledc_mode_t, ledc_timer_t);
int ledc_timer_rst(ledc_mode_t, ledc_timer_t);
