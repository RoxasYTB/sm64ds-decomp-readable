#pragma thumb on
asm void SVC_WaitVBlankIntr(void) {
    mov r2, #0
    swi 0x05
    bx lr
}
