extern void AutoloadCallback(void* argv[]);
extern char BuildInfo[];
asm void run_autoload(void) {
    ldr     r0, =BuildInfo
    ldr     r1, [r0]
    ldr     r2, [r0, #4]
    ldr     r3, [r0, #8]
outer:
    cmp     r1, r2
    beq     tail
    ldr     r4, [r1], #4
    ldr     r5, [r1], #4
    add     r6, r4, r5
in1:
    cmp     r4, r6
    ldrmi   r7, [r3], #4
    strmi   r7, [r4], #4
    bmi     in1
    ldr     r5, [r1], #4
    add     r6, r4, r5
    mov     r7, #0
in2:
    cmp     r4, r6
    strlo   r7, [r4], #4
    blo     in2
    beq     outer
tail:
    ldr     r4, [r0, #0xc]
    ldr     r6, [r0, #0x10]
    mov     r7, #0
in3:
    cmp     r4, r6
    strlo   r7, [r4], #4
    blo     in3
    b       AutoloadCallback
}
