#pragma thumb on
asm void SVC_UncompressRL16FromDevice(void) {
    swi 0x15
    bx lr
}
