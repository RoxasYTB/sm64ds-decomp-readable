asm void ClearMemory32ByteBlocks(void *p, unsigned int n) {
    mov r1, r1, lsr #5
    mov r1, r1, lsl #5
    add r2, r0, r1
    mov r3, #0
    mov r4, r3
    mov r5, r3
    mov r6, r3
    mov r7, r3
    mov r8, r3
    mov r9, r3
    mov r10, r3
loop:
    cmp r0, r2
    stmltia r0!, {r3, r4, r5, r6, r7, r8, r9, r10}
    blt loop
    bx lr
}
