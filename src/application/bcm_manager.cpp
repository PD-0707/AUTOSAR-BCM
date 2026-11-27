#include "bcm_manager.h"

void Bcm_Init(
    BcmInternalState *state,
    BcmOutputs *outputs)
{
    *state = {};
    *outputs = {};

    Wiper_Init(
        &state->wiper,
        &outputs->wiper
    );

    Lighting_Init(
        &state->lighting,
        &outputs->lighting
    );

    Door_Init(
        &state->door,
        &outputs->door
    );

    FaultManager_Init(
        &outputs->diagnostics
    );

    outputs->systemReady = false;
}

void Bcm_RunWiper(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    Wiper_Update(
        &inputs->wiper,
        &state->wiper,
        &outputs->wiper,
        currentTime
    );

    state->wiperExecuted = true;
}

void Bcm_RunLighting(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    Lighting_Update(
        &inputs->lighting,
        &state->lighting,
        &outputs->lighting,
        currentTime
    );

    state->lightingExecuted = true;
}

void Bcm_RunDoor(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    Door_Update(
        &inputs->door,
        &state->door,
        &outputs->door,
        currentTime
    );

    state->doorExecuted = true;
}

void Bcm_RunDiagnostics(
    const BcmInternalState *state,
    BcmOutputs *outputs)
{
    FaultManager_Update(
        &outputs->wiper,
        &outputs->lighting,
        &outputs->door,
        &outputs->diagnostics
    );

    outputs->systemReady =
        state->wiperExecuted &&
        state->lightingExecuted &&
        state->doorExecuted &&
        (outputs->door.unknownDoorMask == 0U);
}

void Bcm_Update(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    Bcm_RunWiper(
        inputs, state, outputs, currentTime
    );

    Bcm_RunLighting(
        inputs, state, outputs, currentTime
    );

    Bcm_RunDoor(
        inputs, state, outputs, currentTime
    );

    Bcm_RunDiagnostics(
        state, outputs
    );
}