#ifndef PWM_DRIVER_H
#define PWM_DRIVER_H

#include <stdint.h>

bool Pwm_Init();

void Pwm_SetDutyPercent(uint8_t percent);

#endif