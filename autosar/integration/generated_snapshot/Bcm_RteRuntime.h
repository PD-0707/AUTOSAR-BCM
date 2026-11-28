// Automatically generated BCM runtime bindings
#ifndef BCM_RTE_RUNTIME_H
#define BCM_RTE_RUNTIME_H
#include "Rte_WiperControl.h"
#include "Rte_LightingControl.h"
#include "Rte_DoorControl.h"

struct RteWiperInputs {
    UInt8 RainSensor_R_RainIntensity;
    UInt32 RainSensor_R_RainSampleTimeStamp;
    Boolean RainSensor_R_RainSampleAvailable;
    UInt8 DriverInput_R_WiperMode;
    UInt8 DriverInput_R_ManualButtonState;
    Boolean MotorFeedback_R_MotorFault;
    Boolean DiagnosticCommand_R_ResetRequest;
    UInt32 SystemTime_R_CurrentTimeMs;
};

struct RteWiperOutputs {
    UInt8 WiperCommand_P_MotorRequest;
    UInt8 WiperStatus_P_HealthStatus;
    Boolean WiperStatus_P_RainRangeFault;
    Boolean WiperStatus_P_RainStaleFault;
    Boolean WiperStatus_P_MotorFaultLatched;
    Boolean WiperStatus_P_InvalidModeFault;
};

void RteRuntime_Init();
void RteRuntime_SetInputs(const RteWiperInputs& inputs);
bool RteRuntime_GetOutputs(RteWiperOutputs& outputs);
void RteRuntime_InvalidateInputs();

struct RteLightingInputs {
    UInt8 AmbientLight_R_AmbientLight;
    UInt32 AmbientLight_R_SampleTimeStamp;
    Boolean AmbientLight_R_SampleAvailable;
    UInt8 LightingMode_R_LightingMode;
    UInt32 LightingTime_R_CurrentTimeMs;
};

struct RteLightingOutputs {
    UInt8 HeadlightCommand_P_HeadlightRequest;
    Boolean LightingStatus_P_RangeFault;
    Boolean LightingStatus_P_StaleFault;
    Boolean LightingStatus_P_InvalidModeFault;
};

void RteLightingRuntime_Init();
void RteLightingRuntime_SetInputs(const RteLightingInputs& inputs);
bool RteLightingRuntime_GetOutputs(RteLightingOutputs& outputs);
void RteLightingRuntime_InvalidateInputs();

struct RteDoorInputs {
    UInt8 DoorFL_R_RawState;
    UInt32 DoorFL_R_SampleTimeStamp;
    Boolean DoorFL_R_SampleAvailable;
    UInt8 DoorFR_R_RawState;
    UInt32 DoorFR_R_SampleTimeStamp;
    Boolean DoorFR_R_SampleAvailable;
    UInt8 DoorRL_R_RawState;
    UInt32 DoorRL_R_SampleTimeStamp;
    Boolean DoorRL_R_SampleAvailable;
    UInt8 DoorRR_R_RawState;
    UInt32 DoorRR_R_SampleTimeStamp;
    Boolean DoorRR_R_SampleAvailable;
    Boolean VehicleState_R_VehicleMoving;
    UInt32 DoorTime_R_CurrentTimeMs;
};

struct RteDoorOutputs {
    UInt8 DoorStatus_P_FrontLeftStatus;
    UInt8 DoorStatus_P_FrontRightStatus;
    UInt8 DoorStatus_P_RearLeftStatus;
    UInt8 DoorStatus_P_RearRightStatus;
    UInt8 DoorStatus_P_OpenDoorMask;
    UInt8 DoorStatus_P_UnknownDoorMask;
    Boolean DoorStatus_P_AnyDoorOpen;
    Boolean DoorCommand_P_DoorAjarWarning;
    Boolean DoorCommand_P_InteriorLightRequest;
    UInt8 DoorDiagnostic_P_RangeFaultMask;
    UInt8 DoorDiagnostic_P_StaleFaultMask;
    Boolean DoorDiagnostic_P_BatterySaverActive;
};

void RteDoorRuntime_Init();
void RteDoorRuntime_SetInputs(const RteDoorInputs& inputs);
bool RteDoorRuntime_GetOutputs(RteDoorOutputs& outputs);
void RteDoorRuntime_InvalidateInputs();

#endif
