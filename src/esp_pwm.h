#pragma once

#include "gauge_logic.h"

class EspPwm : public gauge::PwmDriver {
public:
    bool begin() override;
    bool write(unsigned channel, uint32_t value) override;
    void stop() override;

private:
    bool timerActive_ = false;
    bool channels_[2] = {false, false};
};
