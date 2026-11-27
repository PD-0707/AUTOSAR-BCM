#include "fault_manager.h"

void FaultManager_Init(
    BcmDiagnosticStatus *status)
{
    *status = {};
    status->health = BCM_HEALTH_NORMAL;
}

void FaultManager_Update(
    const WiperOutputs *wiper,
    const LightingOutputs *lighting,
    const DoorOutputs *door,
    BcmDiagnosticStatus *status)
{
    uint32_t currentMask = 0;

    // 1. Wiper faults

    if (wiper->rainRangeFault)
        currentMask |= BCM_FAULT_WIPER_RANGE;

    if (wiper->rainStaleFault)
        currentMask |= BCM_FAULT_WIPER_STALE;

    if (wiper->motorFaultLatched)
        currentMask |= BCM_FAULT_WIPER_MOTOR;

    if (wiper->invalidModeFault)
        currentMask |= BCM_FAULT_WIPER_MODE;

    // 2. Lighting faults

    if (lighting->ambientRangeFault)
        currentMask |= BCM_FAULT_LIGHT_RANGE;

    if (lighting->ambientStaleFault)
        currentMask |= BCM_FAULT_LIGHT_STALE;

    if (lighting->invalidModeFault)
        currentMask |= BCM_FAULT_LIGHT_MODE;

    // 3. Door faults

    currentMask |=
        (static_cast<uint32_t>(
            door->rangeFaultMask & 0x0FU
        ) << 7U);

    currentMask |=
        (static_cast<uint32_t>(
            door->staleFaultMask & 0x0FU
        ) << 11U);

    // 4. Detect fault transitions

    uint32_t previousMask =
        status->activeFaultMask;

    status->newlyActiveMask =
        currentMask & ~previousMask;

    status->newlyClearedMask =
        previousMask & ~currentMask;

    // 5. Update diagnostic registers

    status->activeFaultMask = currentMask;

    status->historicalFaultMask |= currentMask;

    // 6. Determine overall health

    if (currentMask != 0U)
    {
        status->health = BCM_HEALTH_DEGRADED;
    }
    else
    {
        status->health = BCM_HEALTH_NORMAL;
    }
}