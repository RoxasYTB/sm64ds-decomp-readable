#pragma thumb on
asm void SVC_Halt(void) {
    swi 0x06
    bx lr
}
