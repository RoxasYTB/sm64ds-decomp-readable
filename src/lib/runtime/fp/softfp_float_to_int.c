#include "runtime/softfp_traps.h"

extern unsigned int *__rt_fp_status_addr(void);
extern float SoftFp_TrapFloatUnary(float a, int op);

asm int _ffix(int bits)
{
    bic r1, r0, #0x80000000
    mov r2, #0x9e
    subs r2, r2, r1, lsr #23
    ble _L094
    cmp r2, #0x20
    bge _L060
    mov r1, r1, lsl #8
    orr r1, r1, #0x80000000
    cmp r0, #0
    mov r0, r1, lsr r2
    rsbmi r0, r0, #0
    rsb r2, r2, #0x20
    movs r1, r1, lsl r2
    bxeq lr
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x1000
    bne _L0e0
    orr r3, r3, #0x10
    str r3, [r2]
    bx lr
_L060:
    movs r0, r1
    bxeq lr
    mov r0, #0
    stmdb sp!, {r0, r2, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r1, r0
    ldmia sp!, {r0, r2, r3, r12, lr}
    ldr r3, [r1]
    tst r3, #0x1000
    bne _L0e0
    orr r3, r3, #0x10
    str r3, [r1]
    bx lr
_L094:
    cmp r0, #0xcf000000
    beq _L0c0
    stmdb sp!, {r0, r1, r3, r12, lr}
    bl __rt_fp_status_addr
    mov r2, r0
    ldmia sp!, {r0, r1, r3, r12, lr}
    ldr r3, [r2]
    tst r3, #0x100
    bne _L0cc
    orr r3, r3, #1
    str r3, [r2]
_L0c0:
    mvn r0, r0, asr #31
    add r0, r0, #0x80000000
    bx lr
_L0cc:
    ldr r1, =SOFTFP_EXC_INVALID | SOFTFP_ROUND_TOWARD_ZERO | SOFTFP_OP_FFIX
    stmdb sp!, {lr}
    bl SoftFp_TrapFloatUnary
    ldmia sp!, {lr}
    bx lr
_L0e0:
    ldr r1, =SOFTFP_EXC_INEXACT | SOFTFP_ROUND_TOWARD_ZERO | SOFTFP_OP_FFIX
    stmdb sp!, {lr}
    bl SoftFp_TrapFloatUnary
    ldmia sp!, {lr}
    bx lr
}
