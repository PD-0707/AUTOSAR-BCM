#ifndef LIGHTING_CONTROL_H
#define LIGHTING_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

// Driver-selected operating mode
typedef enum
{
    LIGHTING_MODE_OFF = 0,
    LIGHTING_MODE_ON = 1,
    LIGHTING_MODE_AUTO = 2
} LightingMode;

// Actuator command
typedef enum
{
    HEADLIGHT_OFF = 0,
    HEADLIGHT_ON = 1
} HeadlightRequest;

// External inputs
typedef struct
{
    uint8_t ambientLight;
    uint8_t mode;

    uint32_t ambientSampleTimeStamp;
    bool ambientSampleAvailable;

} LightingInputs;

// External outputs
typedef struct
{
    HeadlightRequest headlightRequest;

    bool ambientRangeFault;
    bool ambientStaleFault;
    bool invalidModeFault;

} LightingOutputs;

// Persistent internal memory
typedef struct
{
    HeadlightRequest autoRequest;
    HeadlightRequest pendingRequest;

    bool transitionPending;
    uint32_t transitionStartTime;

} LightingInternalState;

// Function declarations

void Lighting_Init(
    LightingInternalState *state,
    LightingOutputs *outputs
);

HeadlightRequest Lighting_GetAutoRequest(
    uint8_t ambientLight,
    HeadlightRequest previousRequest
);

void Lighting_Update(
    const LightingInputs *inputs,
    LightingInternalState *state,
    LightingOutputs *outputs,
    uint32_t currentTime
);

#endif