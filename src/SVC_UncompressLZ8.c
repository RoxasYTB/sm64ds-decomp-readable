#pragma thumb on
asm void SVC_UncompressLZ8(void) {
    swi 0x11
    bx lr
}
