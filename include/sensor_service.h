#ifndef SENSOR_SERVICE_H
#define SENSOR_SERVICE_H

#include "bcm_manager.h"

void SensorService_Init();

void SensorService_ReadFast(
    BcmInputs *inputs,
    uint32_t now
);

void SensorService_ReadSlow(
    BcmInputs *inputs,
    uint32_t now
);

#endif