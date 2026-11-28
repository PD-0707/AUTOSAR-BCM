/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 23:29:26 2026
 */
/* ================================ [ INCLUDES  ] ============================================== */
#include "kernel_internal.h"
/* ================================ [ MACROS    ] ============================================== */
#ifndef OS_STK_SIZE_SCALER
#define OS_STK_SIZE_SCALER 1
#endif
#ifndef ISR_ATTR
#define ISR_ATTR
#endif
#ifndef ISR_ADDR
#define ISR_ADDR(isr) isr
#endif
#ifdef USE_STDTRACE
#define STD_TRACE_OS2(ev) STD_TRACE_EVENT( &Std_TraceArea_OS, ( ev << TRE_OS_TS_BITS ) | ( TRE_OS_TIMER & TRE_OS_TS_MASK ) )
#endif
/* ================================ [ TYPES     ] ============================================== */
/* ================================ [ DECLARES  ] ============================================== */
void ISR_ATTR __weak default_isr_handle(void) { ShutdownOS(0xEE); }
/* ================================ [ DATAS     ] ============================================== */
static uint32_t TaskIdle_Stack[(1024*OS_STK_SIZE_SCALER+sizeof(uint32_t)-1)/sizeof(uint32_t)];
static uint32_t BcmFastTask_Stack[(4096*OS_STK_SIZE_SCALER+sizeof(uint32_t)-1)/sizeof(uint32_t)];
static uint32_t BcmSlowTask_Stack[(4096*OS_STK_SIZE_SCALER+sizeof(uint32_t)-1)/sizeof(uint32_t)];
#if (OS_STATUS == EXTENDED)
static boolean TaskIdle_CheckAccess(ResourceType ResID)
{
    boolean bAccess = FALSE;

    switch(ResID)
    {
        case RES_SCHEDULER:
            bAccess = TRUE;
        break;
        default:
            break;
    }

    return bAccess;
}
static boolean BcmFastTask_CheckAccess(ResourceType ResID)
{
    boolean bAccess = FALSE;

    switch(ResID)
    {
        case RES_SCHEDULER:
    case RES_ID_BcmResource:
            bAccess = TRUE;
        break;
        default:
            break;
    }

    return bAccess;
}
static boolean BcmSlowTask_CheckAccess(ResourceType ResID)
{
    boolean bAccess = FALSE;

    switch(ResID)
    {
        case RES_SCHEDULER:
    case RES_ID_BcmResource:
            bAccess = TRUE;
        break;
        default:
            break;
    }

    return bAccess;
}
#endif
const TaskConstType TaskConstArray[TASK_NUM] =
{
  {
    /*.pStack =*/ TaskIdle_Stack,
    /*.stackSize =*/ sizeof(TaskIdle_Stack),
    /*.entry =*/ TaskMainTaskIdle,
    #ifdef EXTENDED_TASK
    /*.pEventVar =*/ NULL,
    #endif
    /*.appModeMask =*/ (0 | (OSDEFAULTAPPMODE)),
    #if (OS_STATUS == EXTENDED)
    /*.CheckAccess =*/ TaskIdle_CheckAccess,
    #endif
    /*.name =*/ "TaskIdle",
    /*.initPriority =*/ 0,
    /*.runPriority =*/ 0,
    #ifdef MULTIPLY_TASK_ACTIVATION
    /*.maxActivation =*/ 1,
    #endif
  },
  {
    /*.pStack =*/ BcmFastTask_Stack,
    /*.stackSize =*/ sizeof(BcmFastTask_Stack),
    /*.entry =*/ TaskMainBcmFastTask,
    #ifdef EXTENDED_TASK
    /*.pEventVar =*/ NULL,
    #endif
    /*.appModeMask =*/ 0,
    #if (OS_STATUS == EXTENDED)
    /*.CheckAccess =*/ BcmFastTask_CheckAccess,
    #endif
    /*.name =*/ "BcmFastTask",
    /*.initPriority =*/ OS_PTHREAD_PRIORITY + 3,
    /*.runPriority =*/ OS_PTHREAD_PRIORITY + 3,
    #ifdef MULTIPLY_TASK_ACTIVATION
    /*.maxActivation =*/ 1,
    #endif
  },
  {
    /*.pStack =*/ BcmSlowTask_Stack,
    /*.stackSize =*/ sizeof(BcmSlowTask_Stack),
    /*.entry =*/ TaskMainBcmSlowTask,
    #ifdef EXTENDED_TASK
    /*.pEventVar =*/ NULL,
    #endif
    /*.appModeMask =*/ 0,
    #if (OS_STATUS == EXTENDED)
    /*.CheckAccess =*/ BcmSlowTask_CheckAccess,
    #endif
    /*.name =*/ "BcmSlowTask",
    /*.initPriority =*/ OS_PTHREAD_PRIORITY + 2,
    /*.runPriority =*/ OS_PTHREAD_PRIORITY + 2,
    #ifdef MULTIPLY_TASK_ACTIVATION
    /*.maxActivation =*/ 1,
    #endif
  },
};

const ResourceConstType ResourceConstArray[RESOURCE_NUM] =
{
  {
    /*.ceilPrio =*/ PRIORITY_NUM, /* RES_SCHEDULER */
  },
  {
    /*.ceilPrio =*/ OS_PTHREAD_PRIORITY + 3, /* BcmResource */
  },
};

CounterVarType CounterVarArray[COUNTER_NUM];
const CounterConstType CounterConstArray[COUNTER_NUM] =
{
  {
    /*.name=*/"BcmSystemCounter",
    /*.pVar=*/&CounterVarArray[COUNTER_ID_BcmSystemCounter],
    /*.base=*/{
      /*.maxallowedvalue=*/65535,
    /*.ticksperbase=*/1,
    /*.mincycle=*/1
    }
  },
};

static void BcmFastAlarm_Action(void)
{
  (void)ActivateTask(TASK_ID_BcmFastTask);
}
static void BcmSlowAlarm_Action(void)
{
  (void)ActivateTask(TASK_ID_BcmSlowTask);
}
AlarmVarType AlarmVarArray[ALARM_NUM];
const AlarmConstType AlarmConstArray[ALARM_NUM] =
{
  {
    /*.name=*/"BcmFastAlarm",
    /*.pVar=*/&AlarmVarArray[ALARM_ID_BcmFastAlarm],
    /*.pCounter=*/&CounterConstArray[COUNTER_ID_BcmSystemCounter],
    /*.Action=*/BcmFastAlarm_Action,
    /*.appModeMask=*/(0 | (OSDEFAULTAPPMODE)),
    /*.start=*/10,
    /*.period=*/10,
  },
  {
    /*.name=*/"BcmSlowAlarm",
    /*.pVar=*/&AlarmVarArray[ALARM_ID_BcmSlowAlarm],
    /*.pCounter=*/&CounterConstArray[COUNTER_ID_BcmSystemCounter],
    /*.Action=*/BcmSlowAlarm_Action,
    /*.appModeMask=*/(0 | (OSDEFAULTAPPMODE)),
    /*.start=*/100,
    /*.period=*/100,
  },
};

const TaskType TaskIdle = TASK_ID_TaskIdle;
const TaskType BcmFastTask = TASK_ID_BcmFastTask;
const TaskType BcmSlowTask = TASK_ID_BcmSlowTask;


const ResourceType BcmResource = RES_ID_BcmResource;

const CounterType BcmSystemCounter = COUNTER_ID_BcmSystemCounter;

const AlarmType BcmFastAlarm = ALARM_ID_BcmFastAlarm;
const AlarmType BcmSlowAlarm = ALARM_ID_BcmSlowAlarm;
#ifdef USE_SCHED_FIFO
#ifdef USE_PTHREAD
#endif
static TaskType ReadyFIFO_prio0[6];
static TaskType ReadyFIFO_prio2[6];
static TaskType ReadyFIFO_prio3[6];

const ReadyFIFOType ReadyFIFO[PRIORITY_NUM+1]=
{
#ifdef USE_PTHREAD
#endif
  {
    /*.max=*/6,/* TaskIdle(Activation=1), */
    /*.pFIFO=*/ReadyFIFO_prio0
  },
  {
    /*.max=*/0,
    /*.pFIFO=*/NULL
  },
  {
    /*.max=*/6,/* BcmSlowTask(Activation=1), */
    /*.pFIFO=*/ReadyFIFO_prio2
  },
  {
    /*.max=*/6,/* BcmFastTask(Activation=1), */
    /*.pFIFO=*/ReadyFIFO_prio3
  },
};

#endif
#ifdef USE_STDTRACE
static const Std_TraceEventType lOsTraceTask_B[] = {
  TRE_OS_TASK_IDLE_B,
  TRE_OS_BCM_FAST_TASK_B,
  TRE_OS_BCM_SLOW_TASK_B,
};
static const Std_TraceEventType lOsTraceTask_E[] = {
  TRE_OS_TASK_IDLE_E,
  TRE_OS_BCM_FAST_TASK_E,
  TRE_OS_BCM_SLOW_TASK_E,
};
#endif

/* ================================ [ LOCALS    ] ============================================== */
/* ================================ [ FUNCTIONS ] ============================================== */
#ifdef USE_STDTRACE
void PreTaskHook(void) {
  TaskType tid = 0;
  Std_TraceEventType ev;
  GetTaskID(&tid);
  if ( (TASK_ID_TaskIdle == tid) ) { return; }
  ev = lOsTraceTask_B[tid];
  STD_TRACE_OS2(ev);
}
void PostTaskHook(void) {
  TaskType tid = 0;
  Std_TraceEventType ev;
  GetTaskID(&tid);
  if ( (TASK_ID_TaskIdle == tid) ) { return; }
  ev = lOsTraceTask_E[tid];
  STD_TRACE_OS2(ev);
}
#endif

