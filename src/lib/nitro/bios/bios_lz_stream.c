#pragma thumb on
asm void SVC_UncompressLZ16FromDevice(void) {
    swi 0x12
    bx lr
}
