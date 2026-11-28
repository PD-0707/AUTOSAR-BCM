#ifndef RTOS_TASKS_H
#define RTOS_TASKS_H

#include <stdint.h>
#include <stdbool.h>

#include "bcm_manager.h"

typedef struct
{
    uint32_t executionCount;

    uint32_t minPeriodUs;
    uint32_t maxPeriodUs;

    uint32_t maxExecutionUs;
    uint32_t maxJitterUs;

    uint32_t deadlineMissCount;

} TaskTimingStats;

typedef struct
{
    TaskTimingStats fastTask;
    TaskTimingStats slowTask;

} BcmRuntimeStats;

bool BcmRuntime_Start();

bool BcmRuntime_GetSnapshot(
    BcmOutputs *outputs,
    BcmRuntimeStats *stats
);

#endif