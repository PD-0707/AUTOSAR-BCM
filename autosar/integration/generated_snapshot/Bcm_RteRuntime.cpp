// Automatically generated BCM runtime bindings
#include "Bcm_RteRuntime.h"

namespace WiperBinding {
    static RteWiperInputs inputBuffer{};
    static RteWiperOutputs outputBuffer{};
    static bool inputsValid = false;
    static unsigned int writtenMask = 0;
    constexpr unsigned int ALL_WRITTEN = 63U;
}

void RteRuntime_Init() {
    WiperBinding::inputBuffer = {};
    WiperBinding::outputBuffer = {};
    WiperBinding::inputsValid = false;
    WiperBinding::writtenMask = 0;
}

void RteRuntime_SetInputs(const RteWiperInputs& inputs) {
    WiperBinding::inputBuffer = inputs;
    WiperBinding::inputsValid = true;
    WiperBinding::writtenMask = 0;
}

bool RteRuntime_GetOutputs(RteWiperOutputs& outputs) {
    if (WiperBinding::writtenMask != WiperBinding::ALL_WRITTEN)
        return false;
    outputs = WiperBinding::outputBuffer;
    return true;
}

void RteRuntime_InvalidateInputs() {
    WiperBinding::inputsValid = false;
    WiperBinding::writtenMask = 0;
}

Std_ReturnType Rte_Read_RainSensor_R_RainIntensity(UInt8 *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.RainSensor_R_RainIntensity;
    return E_OK;
}

Std_ReturnType Rte_Read_RainSensor_R_RainSampleTimeStamp(UInt32 *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.RainSensor_R_RainSampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_RainSensor_R_RainSampleAvailable(Boolean *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.RainSensor_R_RainSampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_DriverInput_R_WiperMode(UInt8 *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.DriverInput_R_WiperMode;
    return E_OK;
}

Std_ReturnType Rte_Read_DriverInput_R_ManualButtonState(UInt8 *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.DriverInput_R_ManualButtonState;
    return E_OK;
}

Std_ReturnType Rte_Read_MotorFeedback_R_MotorFault(Boolean *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.MotorFeedback_R_MotorFault;
    return E_OK;
}

Std_ReturnType Rte_Read_DiagnosticCommand_R_ResetRequest(Boolean *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.DiagnosticCommand_R_ResetRequest;
    return E_OK;
}

Std_ReturnType Rte_Read_SystemTime_R_CurrentTimeMs(UInt32 *data) {
    if (!WiperBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = WiperBinding::inputBuffer.SystemTime_R_CurrentTimeMs;
    return E_OK;
}

Std_ReturnType Rte_Write_WiperCommand_P_MotorRequest(UInt8 data) {
    WiperBinding::outputBuffer.WiperCommand_P_MotorRequest = data;
    WiperBinding::writtenMask |= (1U << 0);
    return E_OK;
}

Std_ReturnType Rte_Write_WiperStatus_P_HealthStatus(UInt8 data) {
    WiperBinding::outputBuffer.WiperStatus_P_HealthStatus = data;
    WiperBinding::writtenMask |= (1U << 1);
    return E_OK;
}

Std_ReturnType Rte_Write_WiperStatus_P_RainRangeFault(Boolean data) {
    WiperBinding::outputBuffer.WiperStatus_P_RainRangeFault = data;
    WiperBinding::writtenMask |= (1U << 2);
    return E_OK;
}

Std_ReturnType Rte_Write_WiperStatus_P_RainStaleFault(Boolean data) {
    WiperBinding::outputBuffer.WiperStatus_P_RainStaleFault = data;
    WiperBinding::writtenMask |= (1U << 3);
    return E_OK;
}

Std_ReturnType Rte_Write_WiperStatus_P_MotorFaultLatched(Boolean data) {
    WiperBinding::outputBuffer.WiperStatus_P_MotorFaultLatched = data;
    WiperBinding::writtenMask |= (1U << 4);
    return E_OK;
}

Std_ReturnType Rte_Write_WiperStatus_P_InvalidModeFault(Boolean data) {
    WiperBinding::outputBuffer.WiperStatus_P_InvalidModeFault = data;
    WiperBinding::writtenMask |= (1U << 5);
    return E_OK;
}

namespace LightingBinding {
    static RteLightingInputs inputBuffer{};
    static RteLightingOutputs outputBuffer{};
    static bool inputsValid = false;
    static unsigned int writtenMask = 0;
    constexpr unsigned int ALL_WRITTEN = 15U;
}

void RteLightingRuntime_Init() {
    LightingBinding::inputBuffer = {};
    LightingBinding::outputBuffer = {};
    LightingBinding::inputsValid = false;
    LightingBinding::writtenMask = 0;
}

void RteLightingRuntime_SetInputs(const RteLightingInputs& inputs) {
    LightingBinding::inputBuffer = inputs;
    LightingBinding::inputsValid = true;
    LightingBinding::writtenMask = 0;
}

bool RteLightingRuntime_GetOutputs(RteLightingOutputs& outputs) {
    if (LightingBinding::writtenMask != LightingBinding::ALL_WRITTEN)
        return false;
    outputs = LightingBinding::outputBuffer;
    return true;
}

void RteLightingRuntime_InvalidateInputs() {
    LightingBinding::inputsValid = false;
    LightingBinding::writtenMask = 0;
}

Std_ReturnType Rte_Read_AmbientLight_R_AmbientLight(UInt8 *data) {
    if (!LightingBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = LightingBinding::inputBuffer.AmbientLight_R_AmbientLight;
    return E_OK;
}

Std_ReturnType Rte_Read_AmbientLight_R_SampleTimeStamp(UInt32 *data) {
    if (!LightingBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = LightingBinding::inputBuffer.AmbientLight_R_SampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_AmbientLight_R_SampleAvailable(Boolean *data) {
    if (!LightingBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = LightingBinding::inputBuffer.AmbientLight_R_SampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_LightingMode_R_LightingMode(UInt8 *data) {
    if (!LightingBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = LightingBinding::inputBuffer.LightingMode_R_LightingMode;
    return E_OK;
}

Std_ReturnType Rte_Read_LightingTime_R_CurrentTimeMs(UInt32 *data) {
    if (!LightingBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = LightingBinding::inputBuffer.LightingTime_R_CurrentTimeMs;
    return E_OK;
}

Std_ReturnType Rte_Write_HeadlightCommand_P_HeadlightRequest(UInt8 data) {
    LightingBinding::outputBuffer.HeadlightCommand_P_HeadlightRequest = data;
    LightingBinding::writtenMask |= (1U << 0);
    return E_OK;
}

Std_ReturnType Rte_Write_LightingStatus_P_RangeFault(Boolean data) {
    LightingBinding::outputBuffer.LightingStatus_P_RangeFault = data;
    LightingBinding::writtenMask |= (1U << 1);
    return E_OK;
}

Std_ReturnType Rte_Write_LightingStatus_P_StaleFault(Boolean data) {
    LightingBinding::outputBuffer.LightingStatus_P_StaleFault = data;
    LightingBinding::writtenMask |= (1U << 2);
    return E_OK;
}

Std_ReturnType Rte_Write_LightingStatus_P_InvalidModeFault(Boolean data) {
    LightingBinding::outputBuffer.LightingStatus_P_InvalidModeFault = data;
    LightingBinding::writtenMask |= (1U << 3);
    return E_OK;
}

namespace DoorBinding {
    static RteDoorInputs inputBuffer{};
    static RteDoorOutputs outputBuffer{};
    static bool inputsValid = false;
    static unsigned int writtenMask = 0;
    constexpr unsigned int ALL_WRITTEN = 4095U;
}

void RteDoorRuntime_Init() {
    DoorBinding::inputBuffer = {};
    DoorBinding::outputBuffer = {};
    DoorBinding::inputsValid = false;
    DoorBinding::writtenMask = 0;
}

void RteDoorRuntime_SetInputs(const RteDoorInputs& inputs) {
    DoorBinding::inputBuffer = inputs;
    DoorBinding::inputsValid = true;
    DoorBinding::writtenMask = 0;
}

bool RteDoorRuntime_GetOutputs(RteDoorOutputs& outputs) {
    if (DoorBinding::writtenMask != DoorBinding::ALL_WRITTEN)
        return false;
    outputs = DoorBinding::outputBuffer;
    return true;
}

void RteDoorRuntime_InvalidateInputs() {
    DoorBinding::inputsValid = false;
    DoorBinding::writtenMask = 0;
}

Std_ReturnType Rte_Read_DoorFL_R_RawState(UInt8 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFL_R_RawState;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorFL_R_SampleTimeStamp(UInt32 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFL_R_SampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorFL_R_SampleAvailable(Boolean *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFL_R_SampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorFR_R_RawState(UInt8 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFR_R_RawState;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorFR_R_SampleTimeStamp(UInt32 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFR_R_SampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorFR_R_SampleAvailable(Boolean *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorFR_R_SampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRL_R_RawState(UInt8 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRL_R_RawState;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRL_R_SampleTimeStamp(UInt32 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRL_R_SampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRL_R_SampleAvailable(Boolean *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRL_R_SampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRR_R_RawState(UInt8 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRR_R_RawState;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRR_R_SampleTimeStamp(UInt32 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRR_R_SampleTimeStamp;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorRR_R_SampleAvailable(Boolean *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorRR_R_SampleAvailable;
    return E_OK;
}

Std_ReturnType Rte_Read_VehicleState_R_VehicleMoving(Boolean *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.VehicleState_R_VehicleMoving;
    return E_OK;
}

Std_ReturnType Rte_Read_DoorTime_R_CurrentTimeMs(UInt32 *data) {
    if (!DoorBinding::inputsValid || data == nullptr)
        return E_NOT_OK;
    *data = DoorBinding::inputBuffer.DoorTime_R_CurrentTimeMs;
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_FrontLeftStatus(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_FrontLeftStatus = data;
    DoorBinding::writtenMask |= (1U << 0);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_FrontRightStatus(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_FrontRightStatus = data;
    DoorBinding::writtenMask |= (1U << 1);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_RearLeftStatus(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_RearLeftStatus = data;
    DoorBinding::writtenMask |= (1U << 2);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_RearRightStatus(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_RearRightStatus = data;
    DoorBinding::writtenMask |= (1U << 3);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_OpenDoorMask(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_OpenDoorMask = data;
    DoorBinding::writtenMask |= (1U << 4);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_UnknownDoorMask(UInt8 data) {
    DoorBinding::outputBuffer.DoorStatus_P_UnknownDoorMask = data;
    DoorBinding::writtenMask |= (1U << 5);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorStatus_P_AnyDoorOpen(Boolean data) {
    DoorBinding::outputBuffer.DoorStatus_P_AnyDoorOpen = data;
    DoorBinding::writtenMask |= (1U << 6);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorCommand_P_DoorAjarWarning(Boolean data) {
    DoorBinding::outputBuffer.DoorCommand_P_DoorAjarWarning = data;
    DoorBinding::writtenMask |= (1U << 7);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorCommand_P_InteriorLightRequest(Boolean data) {
    DoorBinding::outputBuffer.DoorCommand_P_InteriorLightRequest = data;
    DoorBinding::writtenMask |= (1U << 8);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorDiagnostic_P_RangeFaultMask(UInt8 data) {
    DoorBinding::outputBuffer.DoorDiagnostic_P_RangeFaultMask = data;
    DoorBinding::writtenMask |= (1U << 9);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorDiagnostic_P_StaleFaultMask(UInt8 data) {
    DoorBinding::outputBuffer.DoorDiagnostic_P_StaleFaultMask = data;
    DoorBinding::writtenMask |= (1U << 10);
    return E_OK;
}

Std_ReturnType Rte_Write_DoorDiagnostic_P_BatterySaverActive(Boolean data) {
    DoorBinding::outputBuffer.DoorDiagnostic_P_BatterySaverActive = data;
    DoorBinding::writtenMask |= (1U << 11);
    return E_OK;
}

