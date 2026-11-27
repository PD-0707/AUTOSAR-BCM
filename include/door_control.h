#ifndef DOOR_CONTROL_H
#define DOOR_CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "bcm_config.h"

typedef enum
{
    DOOR_FRONT_LEFT = 0,
    DOOR_FRONT_RIGHT,
    DOOR_REAR_LEFT,
    DOOR_REAR_RIGHT
} DoorIndex;

typedef enum
{
    DOOR_CLOSED = 0,
    DOOR_OPEN = 1,
    DOOR_UNKNOWN = 2
} DoorStatus;

// Individual door sensor input
typedef struct
{
    uint8_t rawState;
    uint32_t sampleTimeStamp;
    bool sampleAvailable;

} DoorSensorInput;

// Complete controller inputs
typedef struct
{
    DoorSensorInput doors[BCM_DOOR_COUNT];

    bool vehicleMoving;

} DoorInputs;

// Complete controller outputs
typedef struct
{
    DoorStatus doorStatus[BCM_DOOR_COUNT];

    uint8_t openDoorMask;
    uint8_t rangeFaultMask;
    uint8_t staleFaultMask;
    uint8_t unknownDoorMask;

    bool anyDoorOpen;
    bool doorAjarWarning;
    bool interiorLightRequest;
    bool batterySaverActive;

} DoorOutputs;

// Internal memory for one door
typedef struct
{
    DoorStatus stableState;
    DoorStatus candidateState;

    uint32_t candidateStartTime;
    bool transitionPending;

    uint32_t lastSampleTimeStamp;
    bool sampleProcessed;
    bool restartRequired;

} DoorDebounceState;
// Internal memory for the complete controller
typedef struct
{
    DoorDebounceState doors[BCM_DOOR_COUNT];

    uint8_t previousOpenMask;

    bool interiorLightOn;

    bool holdTimerActive;
    uint32_t holdStartTime;

    uint32_t lightOnStartTime;
    bool batterySaverActive;

} DoorInternalState;

void Door_Init(
    DoorInternalState *state,
    DoorOutputs *outputs
);

void Door_Update(
    const DoorInputs *inputs,
    DoorInternalState *state,
    DoorOutputs *outputs,
    uint32_t currentTime
);

#endif