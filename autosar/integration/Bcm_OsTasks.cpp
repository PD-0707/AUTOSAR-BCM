
extern "C"
{
    #include "Os_Cfg.h"
}

#include "bcm_manager.h"

namespace
{
    BcmInputs inputs{};
    BcmOutputs outputs{};
    BcmInternalState state{};

    volatile unsigned int fastExecutions = 0;
    volatile unsigned int slowExecutions = 0;
    volatile unsigned int osErrors = 0;

    // Logical time for the initial virtual integration.
    uint32_t logicalTimeMs = 0;
}

extern "C"
{

void StartupHook(void)
{
    Bcm_Init(&state, &outputs);

    fastExecutions = 0;
    slowExecutions = 0;
    osErrors = 0;
    logicalTimeMs = 0;
}

void ErrorHook(StatusType error)
{
    (void)error;
    ++osErrors;
}

TASK(BcmFastTask)
{
    if (GetResource(BcmResource) == E_OK)
    {
        logicalTimeMs += 10;

        Bcm_RunDoor(
            &inputs,
            &state,
            &outputs,
            logicalTimeMs
        );

        Bcm_RunDiagnostics(
            &state,
            &outputs
        );

        ++fastExecutions;

        ReleaseResource(BcmResource);
    }

    TerminateTask();
}

TASK(BcmSlowTask)
{
    if (GetResource(BcmResource) == E_OK)
    {
        Bcm_RunWiper(
            &inputs,
            &state,
            &outputs,
            logicalTimeMs
        );

        Bcm_RunLighting(
            &inputs,
            &state,
            &outputs,
            logicalTimeMs
        );

        ++slowExecutions;

        ReleaseResource(BcmResource);
    }

    TerminateTask();
}

TASK(TaskIdle)
{
    while (true)
    {
        // Platform-specific idle processing.
    }
}

}
