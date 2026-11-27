#include "wiper_control.h"

WiperRequest Wiper_GetAutoRequest(uint8_t rainIntensity)
{
    WiperRequest request;

    if (rainIntensity > 100)
    {
        request = MOTOR_OPERATION_OFF;
    }
    else if (rainIntensity > 69)
    {
        request = MOTOR_OPERATION_HIGH;
    }
    else if (rainIntensity > 34)
    {
        request = MOTOR_OPERATION_LOW;
    }
    else if (rainIntensity > 9)
    {
        request = MOTOR_OPERATION_INTERMITTENT;
    }
    else
    {
        request = MOTOR_OPERATION_OFF;
    }

    return request;
}

void Wiper_Init(WiperInternalState *state,
                WiperOutputs *outputs)
{
    state->validRainCount = 0;
    state->rainRangeFaultActive = false;
    state->rainStaleFaultActive = false;
    state->motorFaultLatched = false;
    state->manualReleaseRequired = true;
    state->previousResetRequest = false;
    state->lastProcessedRainTimeStamp = 0;
    state->rainSampleProcessed = false;
    outputs->motorRequest = MOTOR_OPERATION_OFF;
    outputs->status = WIPER_HEALTH_STATUS_INHIBITED;
    outputs->rainRangeFault = false;
    outputs->rainStaleFault = false;
    outputs->motorFaultLatched = false;
    outputs->invalidModeFault = false;
}
void Wiper_UpdateRainDiagnostics(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs,
    uint32_t currentTime
){
    uint32_t sampleAge = currentTime - inputs->rainSampleTimeStamp;
    bool rangeFault = inputs->rainSampleAvailable && (inputs->rainIntensity >100);
    bool staleFault = !inputs->rainSampleAvailable || (sampleAge >=300);
    bool newSample = inputs->rainSampleAvailable && (!state->rainSampleProcessed || inputs->rainSampleTimeStamp != state->lastProcessedRainTimeStamp);
    // BLOCK 3: Fault storage and recovery

if (rangeFault)
{
    state->rainRangeFaultActive = true;
}

if (staleFault)
{
    state->rainStaleFaultActive = true;
}

if (rangeFault || staleFault)
{
    state->validRainCount = 0;
}
else if (newSample)
{
    if (state->validRainCount < 3)
    {
        state->validRainCount++;
    }
}

if (state->validRainCount >= 3)
{
    state->rainRangeFaultActive = false;
    state->rainStaleFaultActive = false;
}
    if (newSample){
        state->lastProcessedRainTimeStamp = inputs->rainSampleTimeStamp;
        state->rainSampleProcessed = true;
    }
    outputs->rainRangeFault = state->rainRangeFaultActive;
    outputs->rainStaleFault = state->rainStaleFaultActive;
}
void Wiper_UpdateMotorDiagnostics(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs)
{
    // Detect a fresh diagnostic reset command
    bool resetEdge =
        inputs->resetRequest &&
        !state->previousResetRequest;

    // Fault has the highest priority
    if (inputs->motorFault)
    {
        state->motorFaultLatched = true;
        state->manualReleaseRequired = true;
    }
    else if (resetEdge && state->motorFaultLatched)
    {
        state->motorFaultLatched = false;
        state->manualReleaseRequired = true;
    }

    // Store current signal for next cycle
    state->previousResetRequest =
        inputs->resetRequest;

    // Publish diagnostic status
    outputs->motorFaultLatched =
        state->motorFaultLatched;
}
WiperRequest Wiper_GetManualRequest(
    const WiperInputs *inputs,
    WiperInternalState *state)
{
    if (state->motorFaultLatched)
    {
        return MOTOR_OPERATION_OFF;
    }

    if (inputs->button == BCM_BUTTON_RELEASED)
    {
        state->manualReleaseRequired = false;
        return MOTOR_OPERATION_OFF;
    }

    if (state->manualReleaseRequired)
    {
        return MOTOR_OPERATION_OFF;
    }

    if (inputs->button == BCM_BUTTON_PRESSED)
    {
        return MOTOR_OPERATION_LOW;
    }

    return MOTOR_OPERATION_OFF;
}
void Wiper_Update(
    const WiperInputs *inputs,
    WiperInternalState *state,
    WiperOutputs *outputs,
    uint32_t currentTime)
{
    // STEP 1: Execute diagnostics once
    Wiper_UpdateRainDiagnostics(
        inputs, state, outputs, currentTime);

    Wiper_UpdateMotorDiagnostics(
        inputs, state, outputs);

    // STEP 2: Default output
    outputs->motorRequest = MOTOR_OPERATION_OFF;

    // STEP 3: Validate operating mode
    outputs->invalidModeFault =
        (inputs->mode != WIPERMODE_AUTO) &&
        (inputs->mode != WIPERMODE_MANUAL);

    bool rainFault =
        outputs->rainRangeFault ||
        outputs->rainStaleFault;

    // STEP 4: Highest priority faults
    if (state->motorFaultLatched ||
        outputs->invalidModeFault)
    {
        outputs->status =
            WIPER_HEALTH_STATUS_INHIBITED;

        return;
    }

    // STEP 5: Automatic control
    if (inputs->mode == WIPERMODE_AUTO)
    {
        if (!rainFault)
        {
            outputs->motorRequest =
                Wiper_GetAutoRequest(
                    inputs->rainIntensity);
        }
    }

    // STEP 6: Manual control
    else if (inputs->mode == WIPERMODE_MANUAL)
    {
        outputs->motorRequest =
            Wiper_GetManualRequest(inputs, state);
    }

    // STEP 7: Determine health status
    if (rainFault)
    {
        outputs->status =
            WIPER_HEALTH_STATUS_DEGRADED;
    }
    else
    {
        outputs->status =
            WIPER_HEALTH_STATUS_NORMAL;
    }
}