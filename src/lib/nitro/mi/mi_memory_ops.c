#include "base_types.h"
#include "nitro/mi/mi_memory_ops.h"

asm void MIi_CpuClear16(u16 data, void *destp, u32 size) {
    mov r3, #0
loop:
    cmp r3, r2
    strlth r0, [r1, r3]
    addlt r3, r3, #2
    blt loop
    bx lr
}

asm void MIi_CpuCopy16(const void *srcp, void *destp, u32 size) {
    mov ip, #0
loop:
    cmp ip, r2
    ldrlth r3, [r0, ip]
    strlth r3, [r1, ip]
    addlt ip, ip, #2
    blt loop
    bx lr
}

asm void MIi_CpuClear32(u32 data, void *destp, u32 size) {
    add ip, r1, r2
loop:
    cmp r1, ip
    stmltia r1!, {r0}
    blt loop
    bx lr
}

asm void MIi_CpuCopy32(const void *srcp, void *destp, u32 size) {
    add ip, r1, r2
loop:
    cmp r1, ip
    ldmltia r0!, {r2}
    stmltia r1!, {r2}
    blt loop
    bx lr
}

asm void MIi_CpuClearFast(u32 data, void *destp, u32 size) {
    stmdb sp!, {r4, r5, r6, r7, r8, r9}
    add r9, r1, r2
    mov ip, r2, lsr #5
    add ip, r1, ip, lsl #5
    mov r2, r0
    mov r3, r2
    mov r4, r2
    mov r5, r2
    mov r6, r2
    mov r7, r2
    mov r8, r2
loop32:
    cmp r1, ip
    stmltia r1!, {r0, r2, r3, r4, r5, r6, r7, r8}
    blt loop32
loop4:
    cmp r1, r9
    stmltia r1!, {r0}
    blt loop4
    ldmia sp!, {r4, r5, r6, r7, r8, r9}
    bx lr
}

asm void MIi_CpuCopyFast(const void *srcp, void *destp, u32 size) {
    stmdb sp!, {r4, r5, r6, r7, r8, r9, r10}
    add r10, r1, r2
    mov ip, r2, lsr #5
    add ip, r1, ip, lsl #5
loop32:
    cmp r1, ip
    ldmltia r0!, {r2, r3, r4, r5, r6, r7, r8, r9}
    stmltia r1!, {r2, r3, r4, r5, r6, r7, r8, r9}
    blt loop32
loop4:
    cmp r1, r10
    ldmltia r0!, {r2}
    stmltia r1!, {r2}
    blt loop4
    ldmia sp!, {r4, r5, r6, r7, r8, r9, r10}
    bx lr
}

asm void MI_Copy32B(const void *pSrc, void *pDest) {
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3}
    stmia r1!, {r2, r3}
    bx lr
}

asm void MI_Copy36B(const void *pSrc, void *pDest) {
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    bx lr
}

asm void MI_Copy48B(const void *pSrc, void *pDest) {
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    bx lr
}

asm void MI_CpuFill8(void *dstp, u8 data, u32 size) {
    cmp r2, #0
    bxeq lr
    tst r0, #1
    beq L2c
    ldrh ip, [r0, #-1]
    and ip, ip, #0xff
    orr r3, ip, r1, lsl #8
    strh r3, [r0, #-1]
    add r0, r0, #1
    subs r2, r2, #1
    bxeq lr
L2c:
    cmp r2, #2
    blo L74
    orr r1, r1, r1, lsl #8
    tst r0, #2
    beq L4c
    strh r1, [r0], #2
    subs r2, r2, #2
    bxeq lr
L4c:
    orr r1, r1, r1, lsl #16
    bics r3, r2, #3
    beq L6c
    sub r2, r2, r3
    add ip, r3, r0
L60:
    str r1, [r0], #4
    cmp r0, ip
    blo L60
L6c:
    tst r2, #2
    strneh r1, [r0], #2
L74:
    tst r2, #1
    bxeq lr
    ldrh r3, [r0]
    and r3, r3, #0xff00
    and r1, r1, #0xff
    orr r1, r1, r3
    strh r1, [r0]
    bx lr
}

asm void MI_CpuCopy8(const void *srcp, void *dstp, u32 size) {
    cmp r2, #0
    bxeq lr
    tst r1, #1
    beq L40
    ldrh ip, [r1, #-1]
    and ip, ip, #0xff
    tst r0, #1
    ldrneh r3, [r0, #-1]
    movne r3, r3, lsr #8
    ldreqh r3, [r0]
    orr r3, ip, r3, lsl #8
    strh r3, [r1, #-1]
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bxeq lr
L40:
    eor ip, r1, r0
    tst ip, #1
    beq L94
    bic r0, r0, #1
    ldrh ip, [r0], #2
    mov r3, ip, lsr #8
    subs r2, r2, #2
    blo L78
L60:
    ldrh ip, [r0], #2
    orr ip, r3, ip, lsl #8
    strh ip, [r1], #2
    mov r3, ip, lsr #0x10
    subs r2, r2, #2
    bhs L60
L78:
    tst r2, #1
    bxeq lr
    ldrh ip, [r1]
    and ip, ip, #0xff00
    orr ip, ip, r3
    strh ip, [r1]
    bx lr
L94:
    tst ip, #2
    beq Lc0
    bics r3, r2, #1
    beq L10c
    sub r2, r2, r3
    add ip, r3, r1
Lac:
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    cmp r1, ip
    blo Lac
    b L10c
Lc0:
    cmp r2, #2
    blo L10c
    tst r1, #2
    beq Le0
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    subs r2, r2, #2
    bxeq lr
Le0:
    bics r3, r2, #3
    beq L100
    sub r2, r2, r3
    add ip, r3, r1
Lf0:
    ldr r3, [r0], #4
    str r3, [r1], #4
    cmp r1, ip
    blo Lf0
L100:
    tst r2, #2
    ldrneh r3, [r0], #2
    strneh r3, [r1], #2
L10c:
    tst r2, #1
    bxeq lr
    ldrh r2, [r1]
    ldrh r0, [r0]
    and r2, r2, #0xff00
    and r0, r0, #0xff
    orr r0, r2, r0
    strh r0, [r1]
    bx lr
}
