/**
 * SSAS - Simple Smart Automotive Software
 * Copyright (C) 2021-2026 Parai Wang <parai@foxmail.com>
 *
 * Generated at Sat Nov 28 23:29:26 2026
 */
/* ================================ [ INCLUDES  ] ============================================== */
#include "Std_Trace.h"
#ifdef USE_SHELL
#include "shell.h"
#endif
/* ================================ [ MACROS    ] ============================================== */
/* ================================ [ TYPES     ] ============================================== */
/* ================================ [ DECLARES  ] ============================================== */
/* ================================ [ DATAS     ] ============================================== */
RB_DECLARE(TraceAreaOS, Std_TraceEventType, 1024);
const Std_TraceAreaType Std_TraceArea_OS = {
  &rb_TraceAreaOS,
};

/* ================================ [ LOCALS    ] ============================================== */
/* ================================ [ FUNCTIONS ] ============================================== */
#ifdef USE_SHELL
static int Shell_TraceOS(int argc, const char *argv[]) {
  Std_TraceDump(&Std_TraceArea_OS);
  return 0;
}
SHELL_REGISTER(trace_os, "trace_os\n", Shell_TraceOS)
#endif
