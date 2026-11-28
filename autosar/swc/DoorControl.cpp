
#include "Rte_DoorControl.h"
#include "door_control.h"

namespace {

    DoorInternalState doorState{};
    DoorOutputs doorOutputs{};

    using ReadUInt8 =
        Std_ReturnType (*)(UInt8*);

    using ReadUInt32 =
        Std_ReturnType (*)(UInt32*);

    using ReadBoolean =
        Std_ReturnType (*)(Boolean*);

    struct DoorReader
    {
        ReadUInt8 readState;
        ReadUInt32 readTime;
        ReadBoolean readAvailable;
    };

    const DoorReader readers[] = {
        {
            Rte_Read_DoorFL_R_RawState,
            Rte_Read_DoorFL_R_SampleTimeStamp,
            Rte_Read_DoorFL_R_SampleAvailable
        },
        {
            Rte_Read_DoorFR_R_RawState,
            Rte_Read_DoorFR_R_SampleTimeStamp,
            Rte_Read_DoorFR_R_SampleAvailable
        },
        {
            Rte_Read_DoorRL_R_RawState,
            Rte_Read_DoorRL_R_SampleTimeStamp,
            Rte_Read_DoorRL_R_SampleAvailable
        },
        {
            Rte_Read_DoorRR_R_RawState,
            Rte_Read_DoorRR_R_SampleTimeStamp,
            Rte_Read_DoorRR_R_SampleAvailable
        }
    };

    static_assert(
        sizeof(readers) / sizeof(readers[0])
            == BCM_DOOR_COUNT,
        "Door reader count mismatch"
    );

    void PublishOutputs()
    {
        Rte_Write_DoorStatus_P_FrontLeftStatus(
            static_cast<UInt8>(doorOutputs.doorStatus[0])
        );

        Rte_Write_DoorStatus_P_FrontRightStatus(
            static_cast<UInt8>(doorOutputs.doorStatus[1])
        );

        Rte_Write_DoorStatus_P_RearLeftStatus(
            static_cast<UInt8>(doorOutputs.doorStatus[2])
        );

        Rte_Write_DoorStatus_P_RearRightStatus(
            static_cast<UInt8>(doorOutputs.doorStatus[3])
        );

        Rte_Write_DoorStatus_P_OpenDoorMask(
            doorOutputs.openDoorMask
        );

        Rte_Write_DoorStatus_P_UnknownDoorMask(
            doorOutputs.unknownDoorMask
        );

        Rte_Write_DoorStatus_P_AnyDoorOpen(
            doorOutputs.anyDoorOpen
        );

        Rte_Write_DoorCommand_P_DoorAjarWarning(
            doorOutputs.doorAjarWarning
        );

        Rte_Write_DoorCommand_P_InteriorLightRequest(
            doorOutputs.interiorLightRequest
        );

        Rte_Write_DoorDiagnostic_P_RangeFaultMask(
            doorOutputs.rangeFaultMask
        );

        Rte_Write_DoorDiagnostic_P_StaleFaultMask(
            doorOutputs.staleFaultMask
        );

        Rte_Write_DoorDiagnostic_P_BatterySaverActive(
            doorOutputs.batterySaverActive
        );
    }
}

void DoorControl_Init(void)
{
    Door_Init(&doorState, &doorOutputs);

    PublishOutputs();
}

void DoorControl_Run(void)
{
    DoorInputs inputs{};

    UInt32 currentTime = 0;
    Boolean moving = 0;

    bool timeValid = (
        Rte_Read_DoorTime_R_CurrentTimeMs(
            &currentTime
        ) == E_OK
    );

    bool movingValid = (
        Rte_Read_VehicleState_R_VehicleMoving(
            &moving
        ) == E_OK
    );

    inputs.vehicleMoving =
        movingValid ? (moving != 0) : true;

    for (unsigned int i = 0;
         i < BCM_DOOR_COUNT;
         ++i)
    {
        UInt8 raw = 0;
        UInt32 timestamp = 0;
        Boolean available = 0;

        bool success = true;

        success &= (
            readers[i].readState(&raw) == E_OK
        );

        success &= (
            readers[i].readTime(&timestamp) == E_OK
        );

        success &= (
            readers[i].readAvailable(&available) == E_OK
        );

        inputs.doors[i].rawState = raw;

        inputs.doors[i].sampleTimeStamp =
            timestamp;

        inputs.doors[i].sampleAvailable =
            success && (available != 0);
    }

    if (!timeValid)
    {
        Door_Init(&doorState, &doorOutputs);

        doorOutputs.staleFaultMask =
            (1U << BCM_DOOR_COUNT) - 1U;

        doorOutputs.doorAjarWarning = true;

        PublishOutputs();
        return;
    }

    Door_Update(
        &inputs,
        &doorState,
        &doorOutputs,
        currentTime
    );

    PublishOutputs();
}
