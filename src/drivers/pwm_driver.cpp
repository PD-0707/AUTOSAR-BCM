#include <Arduino.h>
#include "pwm_driver.h"
#include "bcm_pins.h"

namespace
{
    constexpr uint8_t PWM_CHANNEL = 0;
    constexpr uint32_t PWM_FREQUENCY = 1000;
    constexpr uint8_t PWM_RESOLUTION = 8;
    constexpr uint32_t PWM_MAX_DUTY = 255;
}

bool Pwm_Init()
{
    double frequency = ledcSetup(
        PWM_CHANNEL,
        PWM_FREQUENCY,
        PWM_RESOLUTION
    );

    if (frequency <= 0)
    {
        return false;
    }

    ledcAttachPin(PIN_WIPER_PWM, PWM_CHANNEL);

    ledcWrite(PWM_CHANNEL, 0);

    return true;
}

void Pwm_SetDutyPercent(uint8_t percent)
{
    if (percent > 100U)
    {
        percent = 100U;
    }

    uint32_t duty =
        (percent * PWM_MAX_DUTY) / 100U;

    ledcWrite(PWM_CHANNEL, duty);
}