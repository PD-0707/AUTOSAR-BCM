#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <esp_timer.h>

#include "rtos_tasks.h"
constexpr bool ENABLE_TIMING_FAULT = false;

constexpr uint32_t INJECTED_LOAD_US = 30000;

void InjectComputationalLoad(uint32_t durationUs)
{
    int64_t start = esp_timer_get_time();

    while (esp_timer_get_time() - start < durationUs)
    {
        asm volatile("nop");
    }
}
namespace
{
    constexpr uint32_t FAST_PERIOD_MS = 10;
    constexpr uint32_t SLOW_PERIOD_MS = 100;

    BcmInputs inputs{};
    BcmOutputs outputs{};
    BcmInternalState state{};

    BcmRuntimeStats timing{};

    SemaphoreHandle_t bcmMutex = nullptr;

    TaskHandle_t fastHandle = nullptr;
    TaskHandle_t slowHandle = nullptr;

    bool runtimeStarted = false;

    void InitTiming(TaskTimingStats *stats)
    {
        *stats = {};
        stats->minPeriodUs = UINT32_MAX;
    }

    void UpdateTiming(
        TaskTimingStats *stats,
        uint64_t start,
        uint64_t finish,
        uint64_t previousStart,
        uint64_t scheduledRelease,
        uint32_t expectedPeriodUs)
    {
        if (stats->executionCount > 0)
        {
            uint32_t period =
                static_cast<uint32_t>(
                    start - previousStart
                );

            if (period < stats->minPeriodUs)
                stats->minPeriodUs = period;

            if (period > stats->maxPeriodUs)
                stats->maxPeriodUs = period;

            uint32_t jitter =
                period > expectedPeriodUs
                ? period - expectedPeriodUs
                : expectedPeriodUs - period;

            if (jitter > stats->maxJitterUs)
                stats->maxJitterUs = jitter;
        }

        uint32_t execution =
            static_cast<uint32_t>(
                finish - start
            );

        if (execution > stats->maxExecutionUs)
            stats->maxExecutionUs = execution;

        if (finish >
            scheduledRelease + expectedPeriodUs)
        {
            stats->deadlineMissCount++;
        }

        stats->executionCount++;
    }

    // Temporary simulated sensor acquisition.
    // Physical drivers will replace these in Hour 3.

    void AcquireFastInputs(uint32_t now)
    {
        inputs.door.vehicleMoving = true;

        for (uint8_t i = 0;
             i < BCM_DOOR_COUNT; i++)
        {
            inputs.door.doors[i].rawState = 0;

            inputs.door.doors[i].sampleAvailable =
                true;

            inputs.door.doors[i].sampleTimeStamp =
                now;
        }
    }

    void AcquireSlowInputs(uint32_t now)
    {
        inputs.wiper.mode = WIPERMODE_AUTO;
        inputs.wiper.rainIntensity = 80;
        inputs.wiper.button = BCM_BUTTON_RELEASED;

        inputs.wiper.motorFault = false;
        inputs.wiper.resetRequest = false;

        inputs.wiper.rainSampleAvailable = true;
        inputs.wiper.rainSampleTimeStamp = now;

        inputs.lighting.mode = LIGHTING_MODE_AUTO;
        inputs.lighting.ambientLight = 20;

        inputs.lighting.ambientSampleAvailable =
            true;

        inputs.lighting.ambientSampleTimeStamp =
            now;
    }

    void FastTask(void *parameter)
    {
        // Wait until both tasks have been created.
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        TickType_t lastWakeTime =
            xTaskGetTickCount();

        uint64_t scheduledRelease =
            esp_timer_get_time();

        uint64_t previousStart = 0;

        for (;;)
        {
            uint64_t start =
                esp_timer_get_time();

            xSemaphoreTake(
                bcmMutex, portMAX_DELAY
            );

            uint32_t now = millis();

            AcquireFastInputs(now);

            Bcm_RunDoor(
                &inputs, &state, &outputs, now
            );

            Bcm_RunDiagnostics(
                &state, &outputs
            );

            uint64_t finish =
                esp_timer_get_time();

            UpdateTiming(
                &timing.fastTask,
                start,
                finish,
                previousStart,
                scheduledRelease,
                FAST_PERIOD_MS * 1000U
            );

            xSemaphoreGive(bcmMutex);

            previousStart = start;

            scheduledRelease +=
                FAST_PERIOD_MS * 1000ULL;

            vTaskDelayUntil(
                &lastWakeTime,
                pdMS_TO_TICKS(FAST_PERIOD_MS)
            );
        }
    }

    void SlowTask(void *parameter)
{
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    TickType_t lastWakeTime =
        xTaskGetTickCount();

    uint64_t scheduledRelease =
        esp_timer_get_time();

    uint64_t previousStart = 0;

    for (;;)
    {
        uint64_t start = esp_timer_get_time();

        // Acquire mutex only once
        xSemaphoreTake(bcmMutex, portMAX_DELAY);

        // Experiment B: load INSIDE mutex
        if (ENABLE_TIMING_FAULT)
        {
            InjectComputationalLoad(INJECTED_LOAD_US);
        }

        uint32_t now = millis();

        AcquireSlowInputs(now);

        Bcm_RunWiper(
            &inputs, &state, &outputs, now
        );

        Bcm_RunLighting(
            &inputs, &state, &outputs, now
        );

        uint64_t finish = esp_timer_get_time();

        UpdateTiming(
            &timing.slowTask,
            start,
            finish,
            previousStart,
            scheduledRelease,
            SLOW_PERIOD_MS * 1000U
        );

        // Release mutex
        xSemaphoreGive(bcmMutex);

        previousStart = start;

        scheduledRelease +=
            SLOW_PERIOD_MS * 1000ULL;

        vTaskDelayUntil(
            &lastWakeTime,
            pdMS_TO_TICKS(SLOW_PERIOD_MS)
        );
    }
}
}

bool BcmRuntime_Start()
{
    if (runtimeStarted)
        return true;

    bcmMutex = xSemaphoreCreateMutex();

    if (bcmMutex == nullptr)
        return false;

    Bcm_Init(&state, &outputs);

    InitTiming(&timing.fastTask);
    InitTiming(&timing.slowTask);

    BaseType_t fastResult =
        xTaskCreatePinnedToCore(
            FastTask,
            "BCM_Fast",
            4096,
            nullptr,
            3,
            &fastHandle,
            1
        );

    if (fastResult != pdPASS)
    {
        vSemaphoreDelete(bcmMutex);
        bcmMutex = nullptr;
        return false;
    }

    BaseType_t slowResult =
        xTaskCreatePinnedToCore(
            SlowTask,
            "BCM_Slow",
            4096,
            nullptr,
            2,
            &slowHandle,
            1
        );

    if (slowResult != pdPASS)
    {
        vTaskDelete(fastHandle);

        fastHandle = nullptr;

        vSemaphoreDelete(bcmMutex);
        bcmMutex = nullptr;

        return false;
    }

    runtimeStarted = true;

    xTaskNotifyGive(fastHandle);
    xTaskNotifyGive(slowHandle);

    return true;
}

bool BcmRuntime_GetSnapshot(
    BcmOutputs *outputSnapshot,
    BcmRuntimeStats *statsSnapshot)
{
    if (!runtimeStarted ||
        outputSnapshot == nullptr ||
        statsSnapshot == nullptr)
    {
        return false;
    }

    if (xSemaphoreTake(
            bcmMutex,
            pdMS_TO_TICKS(20)
        ) != pdTRUE)
    {
        return false;
    }

    *outputSnapshot = outputs;
    *statsSnapshot = timing;

    xSemaphoreGive(bcmMutex);

    return true;
}