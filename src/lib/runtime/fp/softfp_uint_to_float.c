extern unsigned int *__rt_fp_status_addr(void);

asm float _ffltu(unsigned int value)
{
    cmp r0, #0
    bxeq lr
    mov r3, #0x9e
    bmi _L01c
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
_L01c:
    ands r2, r0, #0xff
    add r0, r0, r0
    mov r0, r0, lsr #9
    orr r0, r0, r3, lsl #23
    bxeq lr
    stmdb sp!, {r0, r2, r3, ip, lr}
    bl __rt_fp_status_addr
    mov r1, r0
    ldmia sp!, {r0, r2, r3, ip, lr}
    ldr r3, [r1]
    tst r3, #0x1000
    dcd 0x1a000032
    orr r3, r3, #0x10
    str r3, [r1]
    tst r3, #0x800000
    bxne lr
    tst r3, #0x400000
    dcd 0x1a000024
    tst r2, #0x80
    bxeq lr
    ands r1, r2, #0x7f
    andeqs r1, r0, #1
    addne r0, r0, #1
    bx lr
}
