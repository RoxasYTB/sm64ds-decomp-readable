#pragma thumb on
asm void SVC_GetCRC16(void) {
    swi 0x0e
    bx lr
}
