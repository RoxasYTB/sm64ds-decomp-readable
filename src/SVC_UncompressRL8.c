#pragma thumb on
asm void SVC_UncompressRL8(void) {
    swi 0x14
    bx lr
}
