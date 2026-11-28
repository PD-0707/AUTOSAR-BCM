#include "sensor_service.h"
#include "gpio_driver.h"
#include "bcm_pins.h"

void SensorService_Init()
{
    Gpio_Init();
}

void SensorService_ReadFast(
    BcmInputs *inputs,
    uint32_t now
)
{
    // Simulated vehicle movement
    inputs->door.vehicleMoving = true;

    for (uint8_t i = 0; i < BCM_DOOR_COUNT; i++)
    {
        inputs->door.doors[i].rawState = 0;

        inputs->door.doors[i].sampleAvailable = true;

        inputs->door.doors[i].sampleTimeStamp = now;
    }

    // Physical front-left door switch
    inputs->door.doors[DOOR_FRONT_LEFT].rawState =
        Gpio_ReadButton(PIN_DOOR_FL) ? 1U : 0U;
}

void SensorService_ReadSlow(
    BcmInputs *inputs,
    uint32_t now
)
{
    // Manual wiper control
    inputs->wiper.mode = WIPERMODE_MANUAL;

    inputs->wiper.button =
        Gpio_ReadButton(PIN_WIPER_BUTTON)
        ? BCM_BUTTON_PRESSED
        : BCM_BUTTON_RELEASED;

    // Simulated rain and motor feedback
    inputs->wiper.rainIntensity = 0;
    inputs->wiper.motorFault = false;
    inputs->wiper.resetRequest = false;

    inputs->wiper.rainSampleAvailable = true;
    inputs->wiper.rainSampleTimeStamp = now;

    // Automatic headlights
    inputs->lighting.mode = LIGHTING_MODE_AUTO;

    inputs->lighting.ambientLight =
        Gpio_ReadButton(PIN_DARK) ? 20U : 80U;

    inputs->lighting.ambientSampleAvailable = true;
    inputs->lighting.ambientSampleTimeStamp = now;
}