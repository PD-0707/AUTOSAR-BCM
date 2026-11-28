#include "Rte_WiperControl.h"
#include "wiper_control.h"

namespace
{
    WiperInternalState wiperState{};
    WiperOutputs wiperOutputs{};

    bool PublishOutputs()
    {
        bool success = true;

        success &= (
            Rte_Write_WiperCommand_P_MotorRequest(
                static_cast<UInt8>(
                    wiperOutputs.motorRequest
                )
            ) == E_OK
        );

        success &= (
            Rte_Write_WiperStatus_P_HealthStatus(
                static_cast<UInt8>(
                    wiperOutputs.status
                )
            ) == E_OK
        );

        success &= (
            Rte_Write_WiperStatus_P_RainRangeFault(
                wiperOutputs.rainRangeFault
            ) == E_OK
        );

        success &= (
            Rte_Write_WiperStatus_P_RainStaleFault(
                wiperOutputs.rainStaleFault
            ) == E_OK
        );

        success &= (
            Rte_Write_WiperStatus_P_MotorFaultLatched(
                wiperOutputs.motorFaultLatched
            ) == E_OK
        );

        success &= (
            Rte_Write_WiperStatus_P_InvalidModeFault(
                wiperOutputs.invalidModeFault
            ) == E_OK
        );

        return success;
    }
}

void WiperControl_Init(void)
{
    Wiper_Init(
        &wiperState,
        &wiperOutputs
    );

    PublishOutputs();
}

void WiperControl_Run(void)
{
    WiperInputs inputs{};

    UInt8 rainIntensity = 0;
    UInt8 mode = 0;
    UInt8 button = 0;

    UInt32 sampleTime = 0;
    UInt32 currentTime = 0;

    Boolean sampleAvailable = 0;
    Boolean motorFault = 0;
    Boolean resetRequest = 0;

    bool readSuccess = true;

    // =================================
    // 1. Acquire RTE inputs
    // =================================

    readSuccess &= (
        Rte_Read_RainSensor_R_RainIntensity(
            &rainIntensity
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_RainSensor_R_RainSampleTimeStamp(
            &sampleTime
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_RainSensor_R_RainSampleAvailable(
            &sampleAvailable
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_DriverInput_R_WiperMode(
            &mode
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_DriverInput_R_ManualButtonState(
            &button
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_MotorFeedback_R_MotorFault(
            &motorFault
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_DiagnosticCommand_R_ResetRequest(
            &resetRequest
        ) == E_OK
    );

    readSuccess &= (
        Rte_Read_SystemTime_R_CurrentTimeMs(
            &currentTime
        ) == E_OK
    );

    // =================================
    // 2. Communication fault containment
    // =================================

    if (!readSuccess)
    {
        wiperState.manualReleaseRequired = true;

        wiperOutputs.motorRequest =
            MOTOR_OPERATION_OFF;

        wiperOutputs.status =
            WIPER_HEALTH_STATUS_INHIBITED;

        PublishOutputs();

        return;
    }

    // =================================
    // 3. Convert RTE inputs
    // =================================

    inputs.rainIntensity = rainIntensity;
    inputs.mode = mode;
    inputs.button = button;

    inputs.motorFault = motorFault != 0;
    inputs.resetRequest = resetRequest != 0;

    inputs.rainSampleTimeStamp = sampleTime;

    inputs.rainSampleAvailable =
        sampleAvailable != 0;

    // =================================
    // 4. Execute application algorithm
    // =================================

    Wiper_Update(
        &inputs,
        &wiperState,
        &wiperOutputs,
        currentTime
    );

    // =================================
    // 5. Publish application outputs
    // =================================

    PublishOutputs();
}