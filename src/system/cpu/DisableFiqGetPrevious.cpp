extern "C" asm int DisableFiqGetPrevious(void) {
    mov r0, #0
    b lbl
    mov r0, #1
    b lbl
lbl:
    ldr r1, =DisableFiqGetPrevious+0x18
    bx r1
    mrs r3, cpsr
    mov r1, r3
    and r1, r1, #0x40
    mov r2, #0x40
    tst r0, r0
    orreq r3, r3, r2
    bicne r3, r3, r2
    msr cpsr_fc, r3
    tst r1, r1
    moveq r0, #1
    movne r0, #0
    bx lr
}
