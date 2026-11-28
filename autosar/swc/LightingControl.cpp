
#include "Rte_LightingControl.h"
#include "lighting_control.h"

namespace {

    LightingInternalState lightingState{};
    LightingOutputs lightingOutputs{};

    void PublishOutputs()
    {
        Rte_Write_HeadlightCommand_P_HeadlightRequest(
            static_cast<UInt8>(
                lightingOutputs.headlightRequest
            )
        );

        Rte_Write_LightingStatus_P_RangeFault(
            lightingOutputs.ambientRangeFault
        );

        Rte_Write_LightingStatus_P_StaleFault(
            lightingOutputs.ambientStaleFault
        );

        Rte_Write_LightingStatus_P_InvalidModeFault(
            lightingOutputs.invalidModeFault
        );
    }
}

void LightingControl_Init(void)
{
    Lighting_Init(
        &lightingState,
        &lightingOutputs
    );

    PublishOutputs();
}

void LightingControl_Run(void)
{
    LightingInputs inputs{};

    UInt8 ambient = 0;
    UInt8 mode = 0;

    UInt32 sampleTime = 0;
    UInt32 currentTime = 0;

    Boolean available = 0;

    bool success = true;

    success &= (
        Rte_Read_AmbientLight_R_AmbientLight(
            &ambient
        ) == E_OK
    );

    success &= (
        Rte_Read_AmbientLight_R_SampleTimeStamp(
            &sampleTime
        ) == E_OK
    );

    success &= (
        Rte_Read_AmbientLight_R_SampleAvailable(
            &available
        ) == E_OK
    );

    success &= (
        Rte_Read_LightingMode_R_LightingMode(
            &mode
        ) == E_OK
    );

    success &= (
        Rte_Read_LightingTime_R_CurrentTimeMs(
            &currentTime
        ) == E_OK
    );

    if (!success)
    {
        lightingState.transitionPending = false;
        lightingState.autoRequest = HEADLIGHT_ON;

        lightingOutputs.headlightRequest =
            HEADLIGHT_ON;

        lightingOutputs.ambientStaleFault = true;

        PublishOutputs();
        return;
    }

    inputs.ambientLight = ambient;
    inputs.mode = mode;

    inputs.ambientSampleTimeStamp = sampleTime;
    inputs.ambientSampleAvailable = available != 0;

    Lighting_Update(
        &inputs,
        &lightingState,
        &lightingOutputs,
        currentTime
    );

    PublishOutputs();
}
