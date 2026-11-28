#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

void Gpio_Init();

bool Gpio_ReadButton(uint8_t pin);

void Gpio_WriteOutput(
    uint8_t pin,
    bool state
);

#endif