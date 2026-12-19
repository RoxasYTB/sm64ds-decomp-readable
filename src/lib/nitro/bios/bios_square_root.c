#pragma thumb on
asm void SVC_Sqrt(void) {
    swi 0x0d
    bx lr
}
