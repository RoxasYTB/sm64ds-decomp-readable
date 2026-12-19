#pragma thumb on
asm void SVC_CpuSetFast(void) {
    swi 0x0c
    bx lr
}
