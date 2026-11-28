#include <Arduino.h>
#include "gpio_driver.h"
#include "bcm_pins.h"

void Gpio_Init()
{
    // Configure inputs
    pinMode(PIN_DOOR_FL, INPUT_PULLUP);
    pinMode(PIN_WIPER_BUTTON, INPUT_PULLUP);
    pinMode(PIN_DARK, INPUT_PULLUP);

    // Configure digital outputs
    pinMode(PIN_HEADLIGHT, OUTPUT);
    pinMode(PIN_DOOR_WARNING, OUTPUT);

    // Initialize outputs to OFF
    digitalWrite(PIN_HEADLIGHT, LOW);
    digitalWrite(PIN_DOOR_WARNING, LOW);
}

bool Gpio_ReadButton(uint8_t pin)
{
    return digitalRead(pin) == LOW;
}

void Gpio_WriteOutput(uint8_t pin, bool state)
{
    digitalWrite(pin, state ? HIGH : LOW);
}