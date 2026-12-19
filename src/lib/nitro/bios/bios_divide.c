#pragma thumb on
asm void SVC_Div(void) {
    swi 0x09
    bx lr
}
