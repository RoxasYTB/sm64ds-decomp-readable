#pragma thumb on
asm void SVC_WaitByLoop(int count) {
    swi 0x03
    bx lr
}
