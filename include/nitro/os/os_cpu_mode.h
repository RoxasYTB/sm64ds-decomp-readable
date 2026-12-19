#ifndef NITRO_OS_SYSTEM_H
#define NITRO_OS_SYSTEM_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum OSProcMode {
    OS_PROCMODE_USER = 0x10,
    OS_PROCMODE_FIQ = 0x11,
    OS_PROCMODE_IRQ = 0x12,
    OS_PROCMODE_SVC = 0x13,
    OS_PROCMODE_ABORT = 0x17,
    OS_PROCMODE_UNDEF = 0x1b,
    OS_PROCMODE_SYS = 0x1f
} OSProcMode;

typedef enum OSIntrMode {
    OS_INTRMODE_DISABLE_IRQ = 0x80,
    OS_INTRMODE_DISABLE_FIQ = 0x40,
    OS_INTRMODE_ENABLE = 0
} OSIntrMode;

OSIntrMode OS_EnableInterrupts(void);
OSIntrMode OS_DisableInterrupts(void);
OSIntrMode OS_RestoreInterrupts(OSIntrMode);
OSIntrMode OS_DisableInterrupts_IrqAndFiq(void);
OSIntrMode OS_RestoreInterrupts_IrqAndFiq(OSIntrMode);
OSProcMode OS_GetProcMode(void);
void OS_Halt(void);

void OS_SpinWait(u32);

void OS_Terminate(void);

#ifdef __cplusplus
}
#endif

#endif
