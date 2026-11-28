#include "bcm_manager.h"
#include "Bcm_RteRuntime.h"
#include "Rte_WiperControl.h"
#include "Rte_LightingControl.h"
#include "Rte_DoorControl.h"
void Bcm_Init(
    BcmInternalState *state,
    BcmOutputs *outputs)
{
    *state = {};
    *outputs = {};

    Wiper_Init(
        &state->wiper,
        &outputs->wiper
    );
    RteRuntime_Init();
WiperControl_Init();

    Lighting_Init(
        &state->lighting,
        &outputs->lighting
    );

    Door_Init(
        &state->door,
        &outputs->door
    );

    FaultManager_Init(
        &outputs->diagnostics
    );

    outputs->systemReady = false;
    RteLightingRuntime_Init();
LightingControl_Init();

RteDoorRuntime_Init();
DoorControl_Init();
}

void Bcm_RunWiper(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime
)
{
    RteWiperInputs rteInputs{};

    // Publish sensor and driver inputs

    rteInputs.RainSensor_R_RainIntensity =
        inputs->wiper.rainIntensity;

    rteInputs.RainSensor_R_RainSampleTimeStamp =
        inputs->wiper.rainSampleTimeStamp;

    rteInputs.RainSensor_R_RainSampleAvailable =
        inputs->wiper.rainSampleAvailable;

    rteInputs.DriverInput_R_WiperMode =
        inputs->wiper.mode;

    rteInputs.DriverInput_R_ManualButtonState =
        inputs->wiper.button;

    rteInputs.MotorFeedback_R_MotorFault =
        inputs->wiper.motorFault;

    rteInputs.DiagnosticCommand_R_ResetRequest =
        inputs->wiper.resetRequest;

    rteInputs.SystemTime_R_CurrentTimeMs =
        currentTime;

    // Transfer inputs into RTE

    RteRuntime_SetInputs(rteInputs);

    // Execute AUTOSAR runnable

    WiperControl_Run();

    // Retrieve published outputs

    RteWiperOutputs rteOutputs{};

    if (RteRuntime_GetOutputs(rteOutputs))
    {
        outputs->wiper.motorRequest =
            static_cast<WiperRequest>(
                rteOutputs.WiperCommand_P_MotorRequest
            );

        outputs->wiper.status =
            static_cast<WiperStatus>(
                rteOutputs.WiperStatus_P_HealthStatus
            );

        outputs->wiper.rainRangeFault =
            rteOutputs.WiperStatus_P_RainRangeFault;

        outputs->wiper.rainStaleFault =
            rteOutputs.WiperStatus_P_RainStaleFault;

        outputs->wiper.motorFaultLatched =
            rteOutputs.WiperStatus_P_MotorFaultLatched;

        outputs->wiper.invalidModeFault =
            rteOutputs.WiperStatus_P_InvalidModeFault;

        state->wiperExecuted = true;
    }
    else
    {
        // Incomplete output communication

        outputs->wiper.motorRequest =
            MOTOR_OPERATION_OFF;

        outputs->wiper.status =
            WIPER_HEALTH_STATUS_INHIBITED;

        state->wiperExecuted = false;
    }
}


void Bcm_RunLighting(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    RteLightingInputs rteInputs{};

    // Publish sensor and driver inputs.

    rteInputs.AmbientLight_R_AmbientLight =
        inputs->lighting.ambientLight;

    rteInputs.AmbientLight_R_SampleTimeStamp =
        inputs->lighting.ambientSampleTimeStamp;

    rteInputs.AmbientLight_R_SampleAvailable =
        inputs->lighting.ambientSampleAvailable;

    rteInputs.LightingMode_R_LightingMode =
        inputs->lighting.mode;

    rteInputs.LightingTime_R_CurrentTimeMs =
        currentTime;

    RteLightingRuntime_SetInputs(rteInputs);

    // Execute the application runnable.

    LightingControl_Run();

    // Retrieve the published outputs.

    RteLightingOutputs rteOutputs{};

    if (RteLightingRuntime_GetOutputs(rteOutputs))
    {
        outputs->lighting.headlightRequest =
            static_cast<HeadlightRequest>(
                rteOutputs.HeadlightCommand_P_HeadlightRequest
            );

        outputs->lighting.ambientRangeFault =
            rteOutputs.LightingStatus_P_RangeFault;

        outputs->lighting.ambientStaleFault =
            rteOutputs.LightingStatus_P_StaleFault;

        outputs->lighting.invalidModeFault =
            rteOutputs.LightingStatus_P_InvalidModeFault;

        state->lightingExecuted = true;
    }
    else
    {
        outputs->lighting.headlightRequest =
            HEADLIGHT_ON;

        outputs->lighting.ambientStaleFault = true;

        state->lightingExecuted = false;
    }
}


void Bcm_RunDoor(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    RteDoorInputs rteInputs{};

    // Front-left door

    rteInputs.DoorFL_R_RawState =
        inputs->door.doors[0].rawState;

    rteInputs.DoorFL_R_SampleTimeStamp =
        inputs->door.doors[0].sampleTimeStamp;

    rteInputs.DoorFL_R_SampleAvailable =
        inputs->door.doors[0].sampleAvailable;

    // Front-right door

    rteInputs.DoorFR_R_RawState =
        inputs->door.doors[1].rawState;

    rteInputs.DoorFR_R_SampleTimeStamp =
        inputs->door.doors[1].sampleTimeStamp;

    rteInputs.DoorFR_R_SampleAvailable =
        inputs->door.doors[1].sampleAvailable;

    // Rear-left door

    rteInputs.DoorRL_R_RawState =
        inputs->door.doors[2].rawState;

    rteInputs.DoorRL_R_SampleTimeStamp =
        inputs->door.doors[2].sampleTimeStamp;

    rteInputs.DoorRL_R_SampleAvailable =
        inputs->door.doors[2].sampleAvailable;

    // Rear-right door

    rteInputs.DoorRR_R_RawState =
        inputs->door.doors[3].rawState;

    rteInputs.DoorRR_R_SampleTimeStamp =
        inputs->door.doors[3].sampleTimeStamp;

    rteInputs.DoorRR_R_SampleAvailable =
        inputs->door.doors[3].sampleAvailable;

    // Shared vehicle information

    rteInputs.VehicleState_R_VehicleMoving =
        inputs->door.vehicleMoving;

    rteInputs.DoorTime_R_CurrentTimeMs =
        currentTime;

    // Publish inputs and execute runnable.

    RteDoorRuntime_SetInputs(rteInputs);

    DoorControl_Run();

    RteDoorOutputs rteOutputs{};

    if (RteDoorRuntime_GetOutputs(rteOutputs))
    {
        outputs->door.doorStatus[0] =
            static_cast<DoorStatus>(
                rteOutputs.DoorStatus_P_FrontLeftStatus
            );

        outputs->door.doorStatus[1] =
            static_cast<DoorStatus>(
                rteOutputs.DoorStatus_P_FrontRightStatus
            );

        outputs->door.doorStatus[2] =
            static_cast<DoorStatus>(
                rteOutputs.DoorStatus_P_RearLeftStatus
            );

        outputs->door.doorStatus[3] =
            static_cast<DoorStatus>(
                rteOutputs.DoorStatus_P_RearRightStatus
            );

        outputs->door.openDoorMask =
            rteOutputs.DoorStatus_P_OpenDoorMask;

        outputs->door.unknownDoorMask =
            rteOutputs.DoorStatus_P_UnknownDoorMask;

        outputs->door.anyDoorOpen =
            rteOutputs.DoorStatus_P_AnyDoorOpen;

        outputs->door.doorAjarWarning =
            rteOutputs.DoorCommand_P_DoorAjarWarning;

        outputs->door.interiorLightRequest =
            rteOutputs.DoorCommand_P_InteriorLightRequest;

        outputs->door.rangeFaultMask =
            rteOutputs.DoorDiagnostic_P_RangeFaultMask;

        outputs->door.staleFaultMask =
            rteOutputs.DoorDiagnostic_P_StaleFaultMask;

        outputs->door.batterySaverActive =
            rteOutputs.DoorDiagnostic_P_BatterySaverActive;

        state->doorExecuted = true;
    }
    else
    {
        outputs->door = {};

        for (unsigned int i = 0;
             i < BCM_DOOR_COUNT;
             ++i)
        {
            outputs->door.doorStatus[i] =
                DOOR_UNKNOWN;
        }

        outputs->door.unknownDoorMask =
            (1U << BCM_DOOR_COUNT) - 1U;

        outputs->door.staleFaultMask =
            (1U << BCM_DOOR_COUNT) - 1U;

        outputs->door.doorAjarWarning = true;

        state->doorExecuted = false;
    }
}

void Bcm_RunDiagnostics(
    const BcmInternalState *state,
    BcmOutputs *outputs)
{
    FaultManager_Update(
        &outputs->wiper,
        &outputs->lighting,
        &outputs->door,
        &outputs->diagnostics
    );

    outputs->systemReady =
        state->wiperExecuted &&
        state->lightingExecuted &&
        state->doorExecuted &&
        (outputs->door.unknownDoorMask == 0U);
}

void Bcm_Update(
    const BcmInputs *inputs,
    BcmInternalState *state,
    BcmOutputs *outputs,
    uint32_t currentTime)
{
    Bcm_RunWiper(
        inputs, state, outputs, currentTime
    );

    Bcm_RunLighting(
        inputs, state, outputs, currentTime
    );

    Bcm_RunDoor(
        inputs, state, outputs, currentTime
    );

    Bcm_RunDiagnostics(
        state, outputs
    );
}