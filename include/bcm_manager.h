#ifndef BCM_MANAGER_H
#define BCM_MANAGER_H

#include "wiper_control.h"
#include "lighting_control.h"
#include "door_control.h"
#include "fault_manager.h"

typedef struct
{
    WiperInputs wiper;
    LightingInputs lighting;
    DoorInputs door;

} BcmInputs;

typedef struct
{
    WiperOutputs wiper;
    LightingOutputs lighting;
    DoorOutputs door;

    BcmDiagnosticStatus diagnostics;

    bool systemReady;

} BcmOutputs;

typedef struct
{
    WiperInternalState wiper;
    LightingInternalState lighting;
    DoorInternalState door;

    bool wiperExecuted;
    bool lightingExecuted;
    bool doorExecuted;

} BcmInternalState;

void Bcm_Init(
    BcmInternalState *state,
    BcmOutputs *outputs
);

void Bcm_RunWiper(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime
);

void Bcm_RunLighting(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime
);

void Bcm_RunDoor(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime
);

void Bcm_RunDiagnostics(
    const BcmInternalState *state,
    BcmOutputs *outputs
);

void Bcm_Update(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime
);

#endif