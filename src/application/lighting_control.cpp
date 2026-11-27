#include "lighting_control.h"
#include "bcm_config.h"

void Lighting_Init(
    LightingInternalState *state,
    LightingOutputs *outputs)
{
    state->autoRequest = HEADLIGHT_OFF;
    state->pendingRequest = HEADLIGHT_OFF;
    state->transitionPending = false;
    state->transitionStartTime = 0;

    outputs->headlightRequest = HEADLIGHT_OFF;
    outputs->ambientRangeFault = false;
    outputs->ambientStaleFault = false;
    outputs->invalidModeFault = false;
}

// ============================================
// HYSTERESIS
// ============================================

HeadlightRequest Lighting_GetAutoRequest(
    uint8_t ambientLight,
    HeadlightRequest previousRequest)
{
    if (ambientLight >= LIGHTING_BRIGHT_THRESHOLD)
    {
        return HEADLIGHT_OFF;
    }
    else if (ambientLight <= LIGHTING_DARK_THRESHOLD)
    {
        return HEADLIGHT_ON;
    }
    else
    {
        return previousRequest;
    }
}

// ============================================
// TEMPORAL FILTERING
// ============================================

static void Lighting_UpdateAutoState(
    const LightingInputs *inputs,
    LightingInternalState *state,
    uint32_t currentTime)
{
    HeadlightRequest desiredRequest =
        Lighting_GetAutoRequest(
            inputs->ambientLight,
            state->autoRequest
        );

    // No transition required
    if (desiredRequest == state->autoRequest)
    {
        state->transitionPending = false;
        return;
    }

    // Start a new transition timer
    if (!state->transitionPending ||
        state->pendingRequest != desiredRequest)
    {
        state->pendingRequest = desiredRequest;
        state->transitionStartTime = currentTime;
        state->transitionPending = true;
    }

    // Select the appropriate confirmation delay
    uint32_t requiredDelay =
        (desiredRequest == HEADLIGHT_ON)
        ? LIGHTING_ON_DELAY_MS
        : LIGHTING_OFF_DELAY_MS;

    uint32_t elapsed =
        currentTime - state->transitionStartTime;

    // Apply the transition after confirmation
    if (elapsed >= requiredDelay)
    {
        state->autoRequest = state->pendingRequest;
        state->transitionPending = false;
    }
}

// ============================================
// SENSOR DIAGNOSTICS
// ============================================

static void Lighting_UpdateDiagnostics(
    const LightingInputs *inputs,
    LightingOutputs *outputs,
    uint32_t currentTime)
{
    uint32_t sampleAge =
        currentTime - inputs->ambientSampleTimeStamp;

    outputs->ambientRangeFault =
        inputs->ambientSampleAvailable &&
        (inputs->ambientLight > 100U);

    outputs->ambientStaleFault =
        !inputs->ambientSampleAvailable ||
        (sampleAge >= LIGHTING_SENSOR_TIMEOUT_MS);

    outputs->invalidModeFault =
        (inputs->mode != LIGHTING_MODE_OFF) &&
        (inputs->mode != LIGHTING_MODE_ON) &&
        (inputs->mode != LIGHTING_MODE_AUTO);
}

// ============================================
// MAIN LIGHTING CONTROLLER
// ============================================

void Lighting_Update(
    const LightingInputs *inputs,
    LightingInternalState *state,
    LightingOutputs *outputs,
    uint32_t currentTime)
{
    Lighting_UpdateDiagnostics(
        inputs,
        outputs,
        currentTime
    );

    bool sensorFault =
        outputs->ambientRangeFault ||
        outputs->ambientStaleFault;

    // Invalid driver mode: conservative fallback
    if (outputs->invalidModeFault)
    {
        outputs->headlightRequest = HEADLIGHT_ON;
        state->autoRequest = HEADLIGHT_ON;
        state->transitionPending = false;
        return;
    }

    switch (inputs->mode)
    {
        case LIGHTING_MODE_OFF:

            outputs->headlightRequest = HEADLIGHT_OFF;
            state->autoRequest = HEADLIGHT_OFF;
            state->transitionPending = false;
            break;

        case LIGHTING_MODE_ON:

            outputs->headlightRequest = HEADLIGHT_ON;
            state->autoRequest = HEADLIGHT_ON;
            state->transitionPending = false;
            break;

        case LIGHTING_MODE_AUTO:

            if (sensorFault)
            {
                // Fault fallback
                state->autoRequest = HEADLIGHT_ON;
                state->transitionPending = false;
            }
            else
            {
                Lighting_UpdateAutoState(
                    inputs,
                    state,
                    currentTime
                );
            }

            outputs->headlightRequest =
                state->autoRequest;

            break;
    }
}