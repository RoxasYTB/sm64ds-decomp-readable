extern void _ull_mod_core(void);

asm unsigned long long _ll_udiv(unsigned long long num, unsigned long long den)
{
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #0
    b _ull_mod_core
}
