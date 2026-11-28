/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 23:29:26 2026
 */
#ifndef STD_TRACE_OS_CFG_H
#define STD_TRACE_OS_CFG_H
/* ================================ [ INCLUDES  ] ============================================== */
#include "Std_Timer.h"
#include "Std_Trace.h"
/* ================================ [ MACROS    ] ============================================== */
#ifndef TRE_OS_TIMER
#define TRE_OS_TIMER Std_GetTime()
#endif

#define TRE_OS_TASK_IDLE_B 0
#define TRE_OS_TASK_IDLE_E 1
#define TRE_OS_BCM_FAST_TASK_B 2
#define TRE_OS_BCM_FAST_TASK_E 3
#define TRE_OS_BCM_SLOW_TASK_B 4
#define TRE_OS_BCM_SLOW_TASK_E 5
#define TRE_OS_MAX 6

#define TRE_OS_ID_BITS 3
#define TRE_OS_TS_BITS 29
#define TRE_OS_TS_MASK 0x1fffffff

#ifdef USE_TRACE_OS
#define STD_TRACE_OS(ev) STD_TRACE_EVENT( &Std_TraceArea_OS, ( (uint32_t)TRE_OS_##ev << TRE_OS_TS_BITS ) | ( TRE_OS_TIMER & TRE_OS_TS_MASK ) )

#define STD_TRACE_OS_MAIN() STD_TRACE_MAIN( &Std_TraceArea_OS )
#else
#define STD_TRACE_OS(ev)
#define STD_TRACE_OS_MAIN()
#endif
/* ================================ [ TYPES     ] ============================================== */
/* ================================ [ DECLARES  ] ============================================== */
extern const Std_TraceAreaType Std_TraceArea_OS;
/* ================================ [ DATAS     ] ============================================== */
/* ================================ [ LOCALS    ] ============================================== */
/* ================================ [ FUNCTIONS ] ============================================== */
#endif /*STD_TRACE_OS_CFG_H */
