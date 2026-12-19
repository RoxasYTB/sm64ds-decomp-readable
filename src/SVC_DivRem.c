#pragma thumb on
asm int SVC_DivRem(int num, int den) {
    swi 0x09
    add r0, r1, #0
    bx lr
}
