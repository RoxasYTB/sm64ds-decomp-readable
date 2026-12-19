#include "runtime/softfp_traps.h"

extern unsigned int *__rt_fp_status_addr(void);
extern double SoftFp_TrapDoubleUnary(double a, int op);

asm long long _ll_ufrom_d(double x)
{
    tst r1, #0x80000000
    bne _L0f0
    ldr r2, =0x0000043e
    subs r2, r2, r1, lsr #20
    blt _L108
    cmp r2, #0x40
    bge _L0b8
    mov r12, r1, lsl #0xb
    orr r12, r12, #0x80000000
    orr r12, r12, r0, lsr #21
    cmp r2, #0x20
    ble _L074
    sub r2, r2, #0x20
    mov r3, r0, lsl #0xb
    mov r1, #0
    mov r0, r12, lsr r2
    rsb r2, r2, #0x20
    orrs r12, r3, r12, lsl r2
    bxeq lr
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x1000
    bne _L14c
    orr r3, r3, #0x10
    str r3, [r2]
    bx lr
_L074:
    mov r3, r0, lsl #0xb
    mov r1, r12, lsr r2
    mov r0, r3, lsr r2
    rsb r2, r2, #0x20
    orr r0, r0, r12, lsl r2
    movs r12, r3, lsl r2
    bxeq lr
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x1000
    bne _L14c
    orr r3, r3, #0x10
    str r3, [r2]
    bx lr
_L0b8:
    orrs r1, r1, r0
    bxeq lr
    mov r1, #0
    mov r0, #0
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x1000
    bne _L14c
    orr r3, r3, #0x10
    str r3, [r2]
    bx lr
_L0f0:
    cmn r1, #0x100000
    cmpeq r0, #0
    bhi _L108
    mov r1, #0
    mov r0, #0
    bx lr
_L108:
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x100
    bne _L138
    orr r3, r3, #1
    str r3, [r2]
    mvn r1, #0
    mvn r0, #0
    bx lr
_L138:
    ldr r2, =SOFTFP_EXC_INVALID | SOFTFP_ROUND_TOWARD_ZERO | SOFTFP_OP_LL_UFROM_D
    stmdb sp!, {lr}
    bl SoftFp_TrapDoubleUnary
    ldmia sp!, {lr}
    bx lr
_L14c:
    ldr r2, =SOFTFP_EXC_INEXACT | SOFTFP_ROUND_TOWARD_ZERO | SOFTFP_OP_LL_UFROM_D
    stmdb sp!, {lr}
    bl SoftFp_TrapDoubleUnary
    ldmia sp!, {lr}
    bx lr
}
