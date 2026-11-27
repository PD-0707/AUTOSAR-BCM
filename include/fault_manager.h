#ifndef FAULT_MANAGER_H
#define FAULT_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

#include "wiper_control.h"
#include "lighting_control.h"
#include "door_control.h"

typedef enum
{
    BCM_HEALTH_NORMAL = 0,
    BCM_HEALTH_DEGRADED = 1

} BcmHealth;

enum BcmFault : uint32_t
{
    BCM_FAULT_WIPER_RANGE = (1UL << 0),
    BCM_FAULT_WIPER_STALE = (1UL << 1),
    BCM_FAULT_WIPER_MOTOR = (1UL << 2),
    BCM_FAULT_WIPER_MODE  = (1UL << 3),

    BCM_FAULT_LIGHT_RANGE = (1UL << 4),
    BCM_FAULT_LIGHT_STALE = (1UL << 5),
    BCM_FAULT_LIGHT_MODE  = (1UL << 6),

    BCM_FAULT_DOOR_FL_RANGE = (1UL << 7),
    BCM_FAULT_DOOR_FR_RANGE = (1UL << 8),
    BCM_FAULT_DOOR_RL_RANGE = (1UL << 9),
    BCM_FAULT_DOOR_RR_RANGE = (1UL << 10),

    BCM_FAULT_DOOR_FL_STALE = (1UL << 11),
    BCM_FAULT_DOOR_FR_STALE = (1UL << 12),
    BCM_FAULT_DOOR_RL_STALE = (1UL << 13),
    BCM_FAULT_DOOR_RR_STALE = (1UL << 14)
};

typedef struct
{
    uint32_t activeFaultMask;
    uint32_t historicalFaultMask;

    uint32_t newlyActiveMask;
    uint32_t newlyClearedMask;

    BcmHealth health;

} BcmDiagnosticStatus;

void FaultManager_Init(
    BcmDiagnosticStatus *status
);

void FaultManager_Update(
    const WiperOutputs *wiper,
    const LightingOutputs *lighting,
    const DoorOutputs *door,
    BcmDiagnosticStatus *status
);

#endif