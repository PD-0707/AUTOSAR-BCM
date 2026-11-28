#ifndef ACTUATOR_SERVICE_H
#define ACTUATOR_SERVICE_H

#include "bcm_manager.h"

bool ActuatorService_Init();

void ActuatorService_ApplyFast(
    const BcmOutputs *outputs
);

void ActuatorService_ApplySlow(
    const BcmOutputs *outputs
);

#endif