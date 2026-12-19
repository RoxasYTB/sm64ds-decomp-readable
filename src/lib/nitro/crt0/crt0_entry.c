#include "nitro/mi/mi_memory_ops.h"
#include "nitro/hw/memory_map.h"
#include "nitro/hw/memory_map_tcm.h"
extern void setup_cp15(void);
extern void MIi_UncompressBackward(void* bottom);
extern void run_autoload(void);
extern void _fp_init(void);
extern void NitroStartUp(void);
extern void __call_static_initializers(void);
extern char BuildInfo[];
extern void OS_IrqHandler(void);
extern void _Z9NitroMainv(void);
extern void SDK_IRQ_STACKSIZE(void);
asm void _start(void) {
    mov     ip, #HW_REG_BASE
    str     ip, [ip, #0x208]
    bl      setup_cp15
    mov     r0, #0x13
    msr     cpsr_c, r0
    ldr     r0, =SDK_AUTOLOAD_DTCM_START
    add     r0, r0, #0x3fc0
    mov     sp, r0
    mov     r0, #0x12
    msr     cpsr_c, r0
    ldr     r0, =SDK_AUTOLOAD_DTCM_START
    add     r0, r0, #0x3fc0
    sub     r0, r0, #0x40
    mov     sp, r0
    ldr     r1, =SDK_IRQ_STACKSIZE
    sub     r1, r0, r1
    mov     r0, #0x1f
    msr     cpsr_fsxc, r0
    sub     sp, r1, #4
    ldr     r1, =BuildInfo
    ldr     r0, [r1, #0x14]
    bl      MIi_UncompressBackward
    bl      run_autoload
    mov     r0, #0
    ldr     r1, =SDK_AUTOLOAD_DTCM_START
    mov     r2, #0x4000
    bl      MIi_CpuClear32
    mov     r0, #0
    ldr     r1, =HW_PLTT
    mov     r2, #0x400
    bl      MIi_CpuClear32
    mov     r0, #0x200
    ldr     r1, =HW_OAM
    mov     r2, #0x400
    bl      MIi_CpuClear32
    ldr     r1, =SDK_AUTOLOAD_DTCM_START
    add     r1, r1, #0x3fc0
    add     r1, r1, #0x3c
    ldr     r0, =OS_IrqHandler
    str     r0, [r1]
    bl      _fp_init
    bl      NitroStartUp
    bl      __call_static_initializers
    ldr     r1, =_Z9NitroMainv
    ldr     lr, =0xffff0000
    bx      r1
}
