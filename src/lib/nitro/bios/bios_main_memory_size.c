#pragma thumb on
asm void SVC_IsMmemExpanded(void) {
    swi 0x0f
    bx lr
}
