extern void _u32_div_f_core(void);
extern void _ll_sdiv_core(void);
extern void _ll_sdiv_L074(void);

asm unsigned long long _ull_mod(unsigned long long num, unsigned long long den)
{
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #1
    orrs r5, r3, r2
    bne _L018
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
_L018:
    orrs r5, r1, r3
    bne _ll_sdiv_L074
    mov r1, r2
    bl _u32_div_f_core
    cmp r4, #0
    movne r0, r1
    mov r1, #0
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, r1
    orr r4, r4, #1
    b _ll_sdiv_core
}
