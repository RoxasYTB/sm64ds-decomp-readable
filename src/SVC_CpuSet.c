#pragma thumb on
asm void SVC_CpuSet(void *src, void *dst, unsigned int ctrl) {
    swi 0x0b
    bx lr
}
