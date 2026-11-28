extern "C" {
#include "Com.h"
#include "Com_Cfg.h"
#include "Std_Timer.h"

#ifdef USE_DEM
#include "Dem.h"
#include "Dem_Cfg.h"
#endif

#ifdef USE_DCM
#include "Dcm.h"
#endif
}

#include "bcm_manager.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace
{
    struct RxMailbox
    {
        uint8_t data[8]{};
        uint32_t timestamp = 0;
        bool available = false;
    };

    std::mutex rxMutex;

    RxMailbox sensorRx;
    RxMailbox driverRx;
    RxMailbox doorRx;

    BcmInputs inputs{};
    BcmOutputs outputs{};
    BcmInternalState state{};

    // BCM_DIAGNOSTIC_BRIDGE
    struct DiagnosticSnapshot
    {
        uint8_t actuator[4]{};
        uint8_t rain = 0;
        uint8_t ambient = 0;
        uint8_t openMask = 0;
        uint8_t unknownMask = 0;
        uint8_t wiperMode = 0;
        uint8_t lightingMode = 0;
        uint32_t active = 0;
        uint32_t historical = 0;
    };

    std::mutex diagnosticMutex;
    DiagnosticSnapshot diagnosticSnapshot{};

#ifdef USE_DEM

    constexpr Dem_EventIdType eventIds[] = {
        DEM_EVENT_ID_WiperRainRange,
        DEM_EVENT_ID_WiperRainStale,
        DEM_EVENT_ID_WiperMotorFault,
        DEM_EVENT_ID_WiperInvalidMode,
        DEM_EVENT_ID_LightingAmbientRange,
        DEM_EVENT_ID_LightingAmbientStale,
        DEM_EVENT_ID_LightingInvalidMode,
        DEM_EVENT_ID_DoorFLRange,
        DEM_EVENT_ID_DoorFRRange,
        DEM_EVENT_ID_DoorRLRange,
        DEM_EVENT_ID_DoorRRRange,
        DEM_EVENT_ID_DoorFLStale,
        DEM_EVENT_ID_DoorFRStale,
        DEM_EVENT_ID_DoorRLStale,
        DEM_EVENT_ID_DoorRRStale
    };

    static_assert(
        sizeof(eventIds) / sizeof(eventIds[0]) == 15,
        "Invalid BCM diagnostic event mapping"
    );

    bool operationCycleStarted = false;

    void ReportDemEvents()
    {
        if (!operationCycleStarted)
        {
            operationCycleStarted =
                Dem_SetOperationCycleState(
                    DEM_OPERATION_CYCLE_POWER,
                    DEM_OPERATION_CYCLE_STARTED
                ) == E_OK;

            if (!operationCycleStarted)
                return;
        }

        for (uint8_t bit = 0; bit < 15U; ++bit)
        {
            const bool failed =
                (outputs.diagnostics.activeFaultMask
                 & (1UL << bit)) != 0U;

            Dem_UdsStatusByteType status = 0;

            if (Dem_GetEventUdsStatus(
                    eventIds[bit], &status) != E_OK)
                continue;

            const bool previousFailed =
                (status & DEM_UDS_STATUS_TF) != 0U;

            const bool notTested =
                (status & DEM_UDS_STATUS_TNCTOC) != 0U ||
                (status & DEM_UDS_STATUS_TNCSLC) != 0U;

            if (notTested || failed != previousFailed)
            {
                Dem_SetEventStatus(
                    eventIds[bit],
                    failed
                    ? DEM_EVENT_STATUS_FAILED
                    : DEM_EVENT_STATUS_PASSED
                );
            }
        }
    }

#endif

    uint32_t lastSlowRun = 0;

    bool manualArmed = false;
    bool resetArmed = false;

    uint32_t NowMs()
    {
        return static_cast<uint32_t>(
            Std_GetTime() / 1000U
        );
    }

    bool IsFresh(
        const RxMailbox& box,
        uint32_t now,
        uint32_t timeout
    )
    {
        return box.available &&
            (uint32_t)(now - box.timestamp) < timeout;
    }

    boolean StoreFrame(
        RxMailbox& box,
        const PduInfoType* info
    )
    {
        if (info == nullptr ||
            info->SduDataPtr == nullptr ||
            info->SduLength != 8U)
        {
            return FALSE;
        }

        std::lock_guard<std::mutex> lock(rxMutex);

        std::memcpy(box.data, info->SduDataPtr, 8U);

        box.timestamp = NowMs();
        box.available = true;

        return TRUE;
    }

    void PublishOutputs(
        bool sensorFresh,
        bool driverFresh
    )
    {
        uint8_t wiper =
            static_cast<uint8_t>(
                outputs.wiper.motorRequest
            );

        uint8_t headlight =
            static_cast<uint8_t>(
                outputs.lighting.headlightRequest
            );

        if (!driverFresh || !sensorFresh)
            wiper = 0U;

        if (!driverFresh)
            headlight = 1U;

        uint8_t doorWarning =
            outputs.door.doorAjarWarning;

        uint8_t interiorLight =
            outputs.door.interiorLightRequest;

        uint8_t ready =
            outputs.systemReady &&
            sensorFresh &&
            driverFresh;

        uint8_t openMask =
            outputs.door.openDoorMask;

        uint8_t unknownMask =
            outputs.door.unknownDoorMask;

        uint32_t active =
            outputs.diagnostics.activeFaultMask;

        uint32_t historical =
            outputs.diagnostics.historicalFaultMask;

        {
            std::lock_guard<std::mutex> lock(
                diagnosticMutex
            );

            diagnosticSnapshot.actuator[0] = wiper;
            diagnosticSnapshot.actuator[1] = headlight;
            diagnosticSnapshot.actuator[2] = doorWarning;
            diagnosticSnapshot.actuator[3] = interiorLight;

            diagnosticSnapshot.rain =
                inputs.wiper.rainIntensity;

            diagnosticSnapshot.ambient =
                inputs.lighting.ambientLight;

            diagnosticSnapshot.openMask = openMask;
            diagnosticSnapshot.unknownMask = unknownMask;

            diagnosticSnapshot.wiperMode =
                inputs.wiper.mode;

            diagnosticSnapshot.lightingMode =
                inputs.lighting.mode;

            diagnosticSnapshot.active = active;
            diagnosticSnapshot.historical = historical;
        }

        Com_SendSignal(COM_SID_WiperRequest, &wiper);
        Com_SendSignal(COM_SID_HeadlightRequest, &headlight);
        Com_SendSignal(COM_SID_DoorAjarWarning, &doorWarning);
        Com_SendSignal(COM_SID_InteriorLightRequest, &interiorLight);
        Com_SendSignal(COM_SID_SystemReady, &ready);
        Com_SendSignal(COM_SID_OpenDoorMask, &openMask);
        Com_SendSignal(COM_SID_UnknownDoorMask, &unknownMask);
        Com_SendSignal(COM_SID_ActiveFaultMask, &active);
        Com_SendSignal(COM_SID_HistoricalFaultMask, &historical);
    }
}

extern "C" boolean
CAN0_BCM_SensorInputs_RX_RxIpduCallout(
    PduIdType id,
    const PduInfoType* info
)
{
    (void)id;
    return StoreFrame(sensorRx, info);
}

extern "C" boolean
CAN0_BCM_DriverInputs_RX_RxIpduCallout(
    PduIdType id,
    const PduInfoType* info
)
{
    (void)id;
    return StoreFrame(driverRx, info);
}

extern "C" boolean
CAN0_BCM_DoorInputs_RX_RxIpduCallout(
    PduIdType id,
    const PduInfoType* info
)
{
    (void)id;
    return StoreFrame(doorRx, info);
}

extern "C" void User_Init(void)
{
    Bcm_Init(&state, &outputs);

    lastSlowRun = NowMs() - 100U;

    manualArmed = false;
    resetArmed = false;

    std::printf(
        "Integrated BCM Application Initialized\n"
    );
}

extern "C" void User_MainTask10ms(void)
{
    RxMailbox sensor;
    RxMailbox driver;
    RxMailbox door;

    uint32_t now;

    {
        std::lock_guard<std::mutex> lock(rxMutex);

        sensor = sensorRx;
        driver = driverRx;
        door = doorRx;

        now = NowMs();
    }

    const bool sensorFresh =
        IsFresh(sensor, now, 300U);

    const bool driverFresh =
        IsFresh(driver, now, 300U);

    const bool doorFresh =
        IsFresh(door, now, 100U);

    inputs.wiper.rainIntensity = sensor.data[0];

    inputs.wiper.rainSampleTimeStamp =
        sensor.timestamp;

    inputs.wiper.rainSampleAvailable =
        sensor.available;

    inputs.wiper.motorFault =
        (sensor.data[2] & 1U) != 0U;

    inputs.lighting.ambientLight = sensor.data[1];

    inputs.lighting.ambientSampleTimeStamp =
        sensor.timestamp;

    inputs.lighting.ambientSampleAvailable =
        sensor.available;

    if (!driverFresh || !sensorFresh)
    {
        manualArmed = false;
        resetArmed = false;
    }

    if (driverFresh)
    {
        inputs.wiper.mode = driver.data[0];
        inputs.lighting.mode = driver.data[2];

        const bool pressed =
            (driver.data[1] & 1U) != 0U;

        const bool reset =
            (driver.data[3] & 1U) != 0U;

        if (!pressed && sensorFresh)
            manualArmed = true;

        if (!reset && sensorFresh)
            resetArmed = true;

        inputs.wiper.button =
            manualArmed && pressed ? 1U : 0U;

        inputs.wiper.resetRequest =
            resetArmed && reset;
    }
    else
    {
        inputs.wiper.mode = 255U;
        inputs.lighting.mode = 255U;
        inputs.wiper.button = 0U;
        inputs.wiper.resetRequest = false;
    }

    for (uint8_t i = 0; i < 4U; ++i)
    {
        inputs.door.doors[i].rawState =
            door.data[i];

        inputs.door.doors[i].sampleTimeStamp =
            door.timestamp;

        inputs.door.doors[i].sampleAvailable =
            door.available;
    }

    inputs.door.vehicleMoving =
        !doorFresh ||
        ((door.data[4] & 1U) != 0U);

    Bcm_RunDoor(
        &inputs, &state, &outputs, now
    );

    if ((uint32_t)(now - lastSlowRun) >= 100U)
    {
        lastSlowRun = now;

        Bcm_RunWiper(
            &inputs, &state, &outputs, now
        );

        Bcm_RunLighting(
            &inputs, &state, &outputs, now
        );
    }

    Bcm_RunDiagnostics(&state, &outputs);

    PublishOutputs(sensorFresh, driverFresh);

#ifdef USE_DEM
    ReportDemEvents();
#endif
}


#ifdef USE_DCM

namespace
{
    Std_ReturnType CopyDid(
        uint8_t* destination,
        uint16_t length,
        const uint8_t* value,
        uint16_t expected,
        Dcm_NegativeResponseCodeType* errorCode
    )
    {
        if (destination == nullptr || length != expected)
        {
            if (errorCode != nullptr)
                *errorCode = 0x13U;

            return E_NOT_OK;
        }

        std::memcpy(destination, value, expected);
        return E_OK;
    }

    void EncodeU32(uint32_t value, uint8_t* data)
    {
        data[0] = static_cast<uint8_t>(value >> 24);
        data[1] = static_cast<uint8_t>(value >> 16);
        data[2] = static_cast<uint8_t>(value >> 8);
        data[3] = static_cast<uint8_t>(value);
    }
}

extern "C" Std_ReturnType Bcm_ReadSoftwareId(
    Dcm_OpStatusType opStatus,
    uint8_t* data,
    uint16_t length,
    Dcm_NegativeResponseCodeType* errorCode
)
{
    (void)opStatus;

    const uint8_t id[8] = {
        'B', 'C', 'M', '-', '0', '1', '0', '0'
    };

    return CopyDid(data, length, id, 8, errorCode);
}

extern "C" Std_ReturnType Bcm_ReadActuatorStatus(
    Dcm_OpStatusType opStatus,
    uint8_t* data,
    uint16_t length,
    Dcm_NegativeResponseCodeType* errorCode
)
{
    (void)opStatus;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    return CopyDid(
        data, length,
        diagnosticSnapshot.actuator,
        4, errorCode
    );
}

extern "C" Std_ReturnType Bcm_ReadActiveFaults(
    Dcm_OpStatusType opStatus,
    uint8_t* data,
    uint16_t length,
    Dcm_NegativeResponseCodeType* errorCode
)
{
    (void)opStatus;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    uint8_t value[4];

    EncodeU32(diagnosticSnapshot.active, value);

    return CopyDid(data, length, value, 4, errorCode);
}

extern "C" Std_ReturnType Bcm_ReadHistoricalFaults(
    Dcm_OpStatusType opStatus,
    uint8_t* data,
    uint16_t length,
    Dcm_NegativeResponseCodeType* errorCode
)
{
    (void)opStatus;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    uint8_t value[4];

    EncodeU32(diagnosticSnapshot.historical, value);

    return CopyDid(data, length, value, 4, errorCode);
}

#endif


// BCM_FREEZE_FRAME_CALLBACKS

#ifdef USE_DEM

extern "C" Std_ReturnType Dem_FFD_GetRainIntensity(
    Dem_EventIdType EventId,
    uint8_t* data,
    Dem_DTCOriginType DTCOrigin
)
{
    (void)EventId;
    (void)DTCOrigin;

    if (data == nullptr)
        return E_NOT_OK;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    data[0] = 0;
    data[1] = diagnosticSnapshot.rain;

    return E_OK;
}

extern "C" Std_ReturnType Dem_FFD_GetAmbientLight(
    Dem_EventIdType EventId,
    uint8_t* data,
    Dem_DTCOriginType DTCOrigin
)
{
    (void)EventId;
    (void)DTCOrigin;

    if (data == nullptr)
        return E_NOT_OK;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    data[0] = 0;
    data[1] = diagnosticSnapshot.ambient;

    return E_OK;
}

extern "C" Std_ReturnType Dem_FFD_GetDoorMasks(
    Dem_EventIdType EventId,
    uint8_t* data,
    Dem_DTCOriginType DTCOrigin
)
{
    (void)EventId;
    (void)DTCOrigin;

    if (data == nullptr)
        return E_NOT_OK;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    data[0] = diagnosticSnapshot.unknownMask;
    data[1] = diagnosticSnapshot.openMask;

    return E_OK;
}

extern "C" Std_ReturnType Dem_FFD_GetBcmContext(
    Dem_EventIdType EventId,
    uint8_t* data,
    Dem_DTCOriginType DTCOrigin
)
{
    (void)EventId;
    (void)DTCOrigin;

    if (data == nullptr)
        return E_NOT_OK;

    std::lock_guard<std::mutex> lock(diagnosticMutex);

    std::memcpy(
        data,
        diagnosticSnapshot.actuator,
        4
    );

    data[4] = diagnosticSnapshot.wiperMode;
    data[5] = diagnosticSnapshot.lightingMode;

    return E_OK;
}

#endif
