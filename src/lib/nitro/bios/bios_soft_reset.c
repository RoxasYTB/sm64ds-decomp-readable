#pragma thumb on
asm void SVC_SoftReset(void) {
    swi 0x00
    bx lr
}
