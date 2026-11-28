/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 23:29:26 2026
 */
#ifndef OS_CFG_H
#define OS_CFG_H
/* ================================ [ INCLUDES  ] ============================================== */
#ifndef MACROS_ONLY
#include "kernel.h"
#include "./GEN/TraceOS_Cfg.h"
#endif
/* ================================ [ MACROS    ] ============================================== */
#define OS_USE_ERROR_HOOK
#define OS_USE_STARTUP_HOOK
#define OS_PTHREAD_NUM 0
#define OS_PTHREAD_PRIORITY 0
#define CPU_CORE_NUMBER 1
#define OS_STATUS EXTENDED


#define PRIORITY_NUM (OS_PTHREAD_PRIORITY+3)
#define ACTIVATION_SUM (4+OS_PTHREAD_NUM)


#define TASK_ID_TaskIdle                         0   /* priority = 0 */
#define TASK_ID_BcmFastTask                      1   /* priority = 3 */
#define TASK_ID_BcmSlowTask                      2   /* priority = 2 */
#define TASK_NUM                                 3


#define RES_ID_BcmResource                      1
#define RESOURCE_NUM 2

#define COUNTER_ID_BcmSystemCounter                 0
#define COUNTER_NUM                                 1

#define ALARM_ID_BcmFastAlarm                     0
#define ALARM_ID_BcmSlowAlarm                     1
#define ALARM_NUM                                 2

#define ISR_NUM  0

/* ================================ [ TYPES     ] ============================================== */
/* ================================ [ DECLARES  ] ============================================== */
/* ================================ [ DATAS     ] ============================================== */
#ifndef MACROS_ONLY
DeclareTask(TaskIdle);
DeclareTask(BcmFastTask);
DeclareTask(BcmSlowTask);


DeclareResource(BcmResource);

DeclareCounter(BcmSystemCounter);

DeclareAlarm(BcmFastAlarm);
DeclareAlarm(BcmSlowAlarm);
#endif
/* ================================ [ LOCALS    ] ============================================== */
/* ================================ [ FUNCTIONS ] ============================================== */
#ifndef MACROS_ONLY
extern TASK(TaskIdle);
extern TASK(BcmFastTask);
extern TASK(BcmSlowTask);


extern ALARM(BcmFastAlarm);
extern ALARM(BcmSlowAlarm);


#endif
#endif /* OS_CFG_H */
