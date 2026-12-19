#pragma thumb on
asm void SVC_WaitIntr(void) {
    swi 0x04
    bx lr
}
