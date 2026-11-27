#include "door_control.h"

// ============================================
// INITIALIZATION
// ============================================

void Door_Init(
    DoorInternalState *state,
    DoorOutputs *outputs)
{
    *state = {};
    *outputs = {};

    for (uint8_t i = 0; i < BCM_DOOR_COUNT; i++)
    {
        state->doors[i].stableState = DOOR_UNKNOWN;
        state->doors[i].candidateState = DOOR_UNKNOWN;

        outputs->doorStatus[i] = DOOR_UNKNOWN;
        outputs->unknownDoorMask |= (1U << i);
    }
}

// ============================================
// REUSABLE DEBOUNCE ALGORITHM
// ============================================

static void Door_UpdateDebounce(
    DoorStatus rawState,
    DoorDebounceState *state,
    uint32_t currentTime)
{
    // No change required
    if (rawState == state->stableState)
    {
        state->transitionPending = false;
        return;
    }

    // New candidate detected
    if (!state->transitionPending ||
        rawState != state->candidateState)
    {
        state->candidateState = rawState;
        state->candidateStartTime = currentTime;
        state->transitionPending = true;
    }

    uint32_t elapsed =
        currentTime - state->candidateStartTime;

    // Confirm stable transition
    if (elapsed >= DOOR_DEBOUNCE_MS)
    {
        state->stableState = state->candidateState;
        state->transitionPending = false;
    }
}

// ============================================
// DOOR SENSOR PROCESSING
// ============================================

static void Door_ProcessSensors(
    const DoorInputs *inputs,
    DoorInternalState *state,
    DoorOutputs *outputs,
    uint32_t currentTime)
{
    outputs->openDoorMask = 0;
    outputs->rangeFaultMask = 0;
    outputs->staleFaultMask = 0;
    outputs->unknownDoorMask = 0;

    for (uint8_t i = 0; i < BCM_DOOR_COUNT; i++)
    {
        const DoorSensorInput *sensor =
            &inputs->doors[i];

        DoorDebounceState *door =
            &state->doors[i];

        uint8_t bit = (1U << i);

        bool rangeFault =
            sensor->sampleAvailable &&
            sensor->rawState > 1U;

        bool staleFault =
            !sensor->sampleAvailable ||
            (currentTime - sensor->sampleTimeStamp
                >= DOOR_SENSOR_TIMEOUT_MS);

        if (rangeFault)
        {
            outputs->rangeFaultMask |= bit;
        }

        if (staleFault)
        {
            outputs->staleFaultMask |= bit;
        }

        bool newSample =
    sensor->sampleAvailable &&
    (
        !door->sampleProcessed ||
        sensor->sampleTimeStamp !=
            door->lastSampleTimeStamp
    );

if (rangeFault || staleFault)
{
    door->stableState = DOOR_UNKNOWN;
    door->transitionPending = false;
    door->restartRequired = true;
}
else if (newSample)
{
    // Restart confirmation after an excessive
    // gap between sensor observations.
    if (door->restartRequired ||
        (door->sampleProcessed &&
         sensor->sampleTimeStamp -
             door->lastSampleTimeStamp > 20U))
    {
        door->transitionPending = false;
    }

    Door_UpdateDebounce(
        static_cast<DoorStatus>(
            sensor->rawState
        ),
        door,
        sensor->sampleTimeStamp
    );

    door->restartRequired = false;
}

if (newSample)
{
    door->lastSampleTimeStamp =
        sensor->sampleTimeStamp;

    door->sampleProcessed = true;
}

        outputs->doorStatus[i] = door->stableState;

        if (door->stableState == DOOR_OPEN)
        {
            outputs->openDoorMask |= bit;
        }
        else if (door->stableState == DOOR_UNKNOWN)
        {
            outputs->unknownDoorMask |= bit;
        }
    }

    outputs->anyDoorOpen =
        outputs->openDoorMask != 0U;

    outputs->doorAjarWarning =
        inputs->vehicleMoving &&
        (
            outputs->anyDoorOpen ||
            outputs->unknownDoorMask != 0U
        );
}

// ============================================
// INTERIOR LIGHTING CONTROL
// ============================================

static void Door_UpdateInteriorLight(
    DoorInternalState *state,
    DoorOutputs *outputs,
    uint32_t currentTime)
{
    bool anyOpen = outputs->anyDoorOpen;

    uint8_t newlyOpenedMask =
        outputs->openDoorMask &
        static_cast<uint8_t>(
            ~state->previousOpenMask
        );

    // New opening event rearms battery saver
    if (newlyOpenedMask != 0U)
    {
        state->batterySaverActive = false;
    }

    if (anyOpen)
    {
        // Cancel delayed switch-off
        state->holdTimerActive = false;

        if (!state->batterySaverActive &&
            !state->interiorLightOn)
        {
            state->interiorLightOn = true;
            state->lightOnStartTime = currentTime;
        }
    }
    else
    {
        if (state->interiorLightOn)
        {
            if (!state->holdTimerActive)
            {
                state->holdTimerActive = true;
                state->holdStartTime = currentTime;
            }

            uint32_t elapsed =
                currentTime - state->holdStartTime;

            if (elapsed >= INTERIOR_LIGHT_HOLD_MS)
            {
                state->interiorLightOn = false;
                state->holdTimerActive = false;
            }
        }
    }

    // Maximum continuous light activation
    if (state->interiorLightOn)
    {
        uint32_t onDuration =
            currentTime - state->lightOnStartTime;

        if (onDuration >= INTERIOR_LIGHT_MAX_ON_MS)
        {
            state->interiorLightOn = false;
            state->holdTimerActive = false;
            state->batterySaverActive = true;
        }
    }

    outputs->interiorLightRequest =
        state->interiorLightOn;

    outputs->batterySaverActive =
        state->batterySaverActive;

    state->previousOpenMask =
        outputs->openDoorMask;
}

// ============================================
// MAIN DOOR CONTROLLER
// ============================================

void Door_Update(
    const DoorInputs *inputs,
    DoorInternalState *state,
    DoorOutputs *outputs,
    uint32_t currentTime)
{
    Door_ProcessSensors(
        inputs,
        state,
        outputs,
        currentTime
    );

    Door_UpdateInteriorLight(
        state,
        outputs,
        currentTime
    );
}