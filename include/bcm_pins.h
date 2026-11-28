#ifndef BCM_PINS_H
#define BCM_PINS_H

#include <stdint.h>

// Digital inputs
constexpr uint8_t PIN_DOOR_FL = 25;
constexpr uint8_t PIN_WIPER_BUTTON = 26;
constexpr uint8_t PIN_DARK = 33;

// Actuator outputs
constexpr uint8_t PIN_HEADLIGHT = 18;
constexpr uint8_t PIN_WIPER_PWM = 19;
constexpr uint8_t PIN_DOOR_WARNING = 21;

#endif