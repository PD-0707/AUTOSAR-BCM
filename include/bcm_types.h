#ifndef BCM_TYPES_H
#define BCM_TYPES_H
#include <stdint.h>
#include <stdbool.h>

typedef enum{
    WIPERMODE_AUTO = 0,
    WIPERMODE_MANUAL = 1
}WiperMode;

typedef enum{
    BCM_BUTTON_PRESSED = 1,
    BCM_BUTTON_RELEASED = 0
}ManualButtonState;

typedef enum{
    MOTOR_OPERATION_OFF = 0,
    MOTOR_OPERATION_LOW = 1,
    MOTOR_OPERATION_INTERMITTENT = 2,
    MOTOR_OPERATION_HIGH = 3
}WiperRequest;

typedef enum{
    WIPER_HEALTH_STATUS_NORMAL = 0,
    WIPER_HEALTH_STATUS_DEGRADED = 1,
    WIPER_HEALTH_STATUS_INHIBITED = 2
}WiperStatus;

typedef struct{
    uint8_t rainIntensity;
    WiperMode mode;
    ManualButtonState button;
    bool motorFault;
    bool resetRequest;
    uint32_t rainSampleTimeStamp;
    bool rainSampleAvailable;
}WiperInputs;

typedef struct{
    WiperRequest motorRequest;
    WiperStatus status;
    bool rainRangeFault;
    bool rainStaleFault;
    bool motorFaultLatched;
    bool invalidModeFault;
}WiperOutputs;

typedef struct{
    uint8_t validRainCount;
    bool rainRangeFaultActive;
    bool rainStaleFaultActive;
    bool motorFaultLatched;
    bool manualReleaseRequired;
    bool previousResetRequest;
    uint32_t lastProcessedRainTimeStamp;
    bool rainSampleProcessed;
}WiperInternalState;
#endif