extern unsigned int* __rt_fp_status_addr(void);
extern float SoftFp_TrapFloatUnary(float a, int op);

asm float _fflt(int value)
{
    ands r2, r0, #0x80000000
    rsbmi r0, r0, #0
    cmp r0, #0
    bxeq lr
    clz r3, r0
    movs r0, r0, lsl r3
    rsb r3, r3, #0x9e
    ands r1, r0, #0xff
    add r0, r0, r0
    orr r0, r2, r0, lsr #9
    orr r0, r0, r3, lsl #23
    bxeq lr
    stmdb sp!, {r0, r1, r2, r3, lr}
    bl __rt_fp_status_addr
    mov r12, r0
    ldmia sp!, {r0, r1, r2, r3, lr}
    ldr r3, [r12]
    tst r3, #0x1000
    bne _L0b0
    orr r3, r3, #0x10
    str r3, [r12]
    tst r3, #0x800000
    bne _L084
    tst r3, #0x400000
    bne _L090
    tst r1, #0x80
    bxeq lr
    ands r3, r1, #0x7f
    andeqs r3, r0, #1
    addne r0, r0, #1
    bx lr
    add r0, r0, #1
    bx lr
_L084:
    tst r3, #0x400000
    addeq r0, r0, r2, lsr #31
    bx lr
_L090:
    cmp r2, #0
    addpl r0, r0, #1
    bx lr
    stmdb sp!, {lr}
    ldr r1, [pc, #0x1c]
    bl SoftFp_TrapFloatUnary
    ldmia sp!, {lr}
    bx lr
_L0b0:
    stmdb sp!, {lr}
    ldr r1, [pc, #0xc]
    bl SoftFp_TrapFloatUnary
    ldmia sp!, {lr}
    bx lr
_pool40000308:
    dcd 0x40000308
_pool40000208:
    dcd 0x40000208
    eor r0, r0, r1
    eor r1, r0, r1
    eor r0, r0, r1
}
