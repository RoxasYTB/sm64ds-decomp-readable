#include "nitro/hw/memory_map_shared.h"
#include "base_types.h"
#include "nitro/hw/memory_map_tcm.h"
#include "nitro/os/os_protection_unit.h"
#include "nitro/os/os_exceptions.h"
#include "nitro/os/os_console_type.h"

#define OS_DEBUGGER_HANDLER_MIN 0x2600000
#define OS_DEBUGGER_HANDLER_MAX 0x2800000

typedef struct OSiExContext {
    u32 cpsr;
    u32 r0;
    u32 r1;
    u32 r2;
    u32 r3;
    u32 r4;
    u32 r5;
    u32 r6;
    u32 r7;
    u32 r8;
    u32 r9;
    u32 r10;
    u32 r11;
    u32 r12;
    u32 sp;
    u32 lr;
    u32 pc;
    u32 sp_svc;
    u32 div_numer_lo;
    u32 div_numer_hi;
    u32 div_denom_lo;
    u32 div_denom_hi;
    u32 sqrt_lo;
    u32 sqrt_hi;
    u32 cp_modes;
    u32 cp15;
    u32 word_68;
    u32 ex_info;
    u32 saved_ip;
    u32 mode_cpsr;
    u32 word_78;
    u32 spsr;
} OSiExContext;

typedef char OSiExContext_size_must_be_0x80[sizeof(OSiExContext) == 0x80 ? 1 : -1];

#define HW_EXCP_VECTOR_BUF_FOR_DEBUGGER HW_EXCP_VECTOR_MAIN

u32 OSi_DebuggerHandler;
void *OSi_UserExceptionHandlerArg;
OSExceptionHandler OSi_UserExceptionHandler;
OSiExContext OSi_ExContext;

void OSi_ExceptionHandler(void);
void OSi_GetAndDisplayContext(void);
void OSi_SetExContext(void);
void OSi_DisplayExContext(void);

void OS_InitException(void) {
    u32 debugger = *(u32 *)HW_EXCP_VECTOR_BUF_FOR_DEBUGGER;
    if (debugger >= OS_DEBUGGER_HANDLER_MIN && debugger < OS_DEBUGGER_HANDLER_MAX)
        OSi_DebuggerHandler = debugger;
    else
        OSi_DebuggerHandler = 0;
    if (OSi_DebuggerHandler == 0 || (OS_GetConsoleType() & OS_CONSOLE_ISDEBUGGER) == 0) {
        *(void **)HW_EXCP_VECTOR_BUF_FOR_DEBUGGER = (void *)OSi_ExceptionHandler;
        *(void **)HW_EXCP_VECTOR_BUF = (void *)OSi_ExceptionHandler;
    }
    OSi_UserExceptionHandler = 0;
}

void OS_SetUserExceptionHandler(OSExceptionHandler handler, void *arg) {
    OSi_UserExceptionHandler = handler;
    OSi_UserExceptionHandlerArg = arg;
}

asm void OSi_ExceptionHandler(void) {
    ldr ip, =OSi_DebuggerHandler
    ldr ip, [ip]
    cmp ip, #0
    movne lr, pc
    bxne ip
    ldr ip, =0x2000000
    stmdb ip!, {r0, r1, r2, r3, sp, lr}
    and r0, sp, #1
    mov sp, ip
    mrs r1, cpsr
    and r1, r1, #0x1f
    teq r1, #0x17
    bne Lnot_abt
    bl OSi_GetAndDisplayContext
    b Lafter
Lnot_abt:
    teq r1, #0x1b
    bne Lafter
    bl OSi_GetAndDisplayContext
Lafter:
    ldr ip, =OSi_DebuggerHandler
    ldr ip, [ip]
    cmp ip, #0
Lspin1:
    beq Lspin1
Lspin2:
    mov r0, r0
    b Lspin2
    ldmia sp!, {r0, r1, r2, r3, ip, lr}
    mov sp, ip
    bx lr
}

asm void OSi_GetAndDisplayContext(void) {
    stmdb sp!, {lr}
    bl OSi_SetExContext
    bl OSi_DisplayExContext
    ldmia sp!, {lr}
    bx lr
}

asm void OSi_SetExContext(void) {
    ldr r1, =OSi_ExContext
    mrs r2, cpsr
    str r2, [r1, #0x74]
    str r0, [r1, #0x6c]
    ldr r0, [ip]
    str r0, [r1, #4]
    ldr r0, [ip, #4]
    str r0, [r1, #8]
    ldr r0, [ip, #8]
    str r0, [r1, #0xc]
    ldr r0, [ip, #0xc]
    str r0, [r1, #0x10]
    ldr r2, [ip, #0x10]
    bic r2, r2, #1
    add r0, r1, #0x14
    stmia r0, {r4, r5, r6, r7, r8, r9, r10, r11}
    str ip, [r1, #0x70]
    ldr r0, [r2]
    str r0, [r1, #0x64]
    ldr r3, [r2, #4]
    str r3, [r1]
    ldr r0, [r2, #8]
    str r0, [r1, #0x34]
    ldr r0, [r2, #0xc]
    str r0, [r1, #0x40]
    mrs r0, cpsr
    orr r3, r3, #0x80
    bic r3, r3, #0x20
    msr cpsr_fsxc, r3
    str sp, [r1, #0x38]
    str lr, [r1, #0x3c]
    mrs r2, spsr
    str r2, [r1, #0x7c]
    msr cpsr_fsxc, r0
    bx lr
}

void OSi_DisplayExContext(void) {
    if (OSi_UserExceptionHandler == 0)
        return;
    asm {
        mov r0, sp
        ldr r1, =0x9f
        msr cpsr_fsxc, r1
        mov sp, r0
    }
    OS_EnableProtectionUnit();
    OSi_UserExceptionHandler((u32)&OSi_ExContext, OSi_UserExceptionHandlerArg);
    OS_DisableProtectionUnit();
}
