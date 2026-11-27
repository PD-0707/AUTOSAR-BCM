#ifndef WIPER_CONTROL_H
#define WIPER_CONTROL_H

#include "bcm_types.h"

void Wiper_Init(
    WiperInternalState *state,
    WiperOutputs *outputs
);

WiperRequest Wiper_GetAutoRequest(
    uint8_t rainIntensity
);

void Wiper_UpdateRainDiagnostics(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs,
    uint32_t currentTime
);

void Wiper_UpdateMotorDiagnostics(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs
);

WiperRequest Wiper_GetManualRequest(
    const WiperInputs *inputs,
    WiperInternalState *state
);

void Wiper_Update(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs,
    uint32_t currentTime
);

#endif