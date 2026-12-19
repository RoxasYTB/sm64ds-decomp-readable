#pragma thumb on
asm void SVC_UncompressHuffmanFromDevice(void) {
    swi 0x13
    bx lr
}
