#pragma thumb on
asm void SVC_UnpackBits(void) {
    swi 0x10
    bx lr
}
