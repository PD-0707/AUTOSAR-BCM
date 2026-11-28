#include "actuator_service.h"
#include "gpio_driver.h"
#include "pwm_driver.h"
#include "bcm_pins.h"

bool ActuatorService_Init()
{
    Gpio_WriteOutput(PIN_HEADLIGHT, false);
    Gpio_WriteOutput(PIN_DOOR_WARNING, false);

    return Pwm_Init();
}

void ActuatorService_ApplyFast(
    const BcmOutputs *outputs
)
{
    Gpio_WriteOutput(
        PIN_DOOR_WARNING,
        outputs->door.doorAjarWarning
    );
}

void ActuatorService_ApplySlow(
    const BcmOutputs *outputs
)
{
    Gpio_WriteOutput(
        PIN_HEADLIGHT,
        outputs->lighting.headlightRequest
            == HEADLIGHT_ON
    );

    uint8_t duty = 0;

    switch (outputs->wiper.motorRequest)
    {
        case MOTOR_OPERATION_OFF:
            duty = 0;
            break;

        case MOTOR_OPERATION_INTERMITTENT:
            duty = 25;
            break;

        case MOTOR_OPERATION_LOW:
            duty = 50;
            break;

        case MOTOR_OPERATION_HIGH:
            duty = 100;
            break;

        default:
            duty = 0;
            break;
    }

    Pwm_SetDutyPercent(duty);
}