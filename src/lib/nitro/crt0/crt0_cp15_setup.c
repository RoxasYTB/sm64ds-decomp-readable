#include "nitro/hw/memory_map.h"
#include "nitro/hw/cpu_arch.h"

#define CP15_INSTRUCTION_ACCESS_PERMISSIONS 0x05100011
#define CP15_DATA_ACCESS_PERMISSIONS        0x15111011

asm void setup_cp15(void)
{
    mrc p15, 0, r0, c1, c0, 0
    ldr r1, =0xf9005
    bic r0, r0, r1
    mcr p15, 0, r0, c1, c0, 0
    mov r0, #0
    mcr p15, 0, r0, c7, c5, 0
    mcr p15, 0, r0, c7, c6, 0
    mcr p15, 0, r0, c7, c10, 4
    ldr r0, =HW_IOREG | HW_C6_PR_64MB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c0, 0
    ldr r0, =HW_MAIN_MEM | HW_C6_PR_4MB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c1, 0
    ldr r0, =HW_MAIN_MEM_SUB | HW_C6_PR_256KB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c2, 0
    ldr r0, =HW_CTRDG_ROM | HW_C6_PR_128MB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c3, 0
    ldr r0, =SDK_AUTOLOAD_DTCM_START
    orr r0, r0, #HW_C6_PR_16KB
    orr r0, r0, #HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c4, 0
    ldr r0, =HW_ITCM_IMAGE | HW_C6_PR_16MB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c5, 0
    ldr r0, =HW_BIOS | HW_C6_PR_32KB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c6, 0
    ldr r0, =HW_MAIN_MEM_SHARED | HW_C6_PR_4KB | HW_C6_PR_ENABLE
    mcr p15, 0, r0, c6, c7, 0
    mov r0, #0x20
    mcr p15, 0, r0, c9, c1, 1
    ldr r0, =SDK_AUTOLOAD_DTCM_START
    orr r0, r0, #0xa
    mcr p15, 0, r0, c9, c1, 0
    mov r0, #0x42
    mcr p15, 0, r0, c2, c0, 1
    mov r0, #0x42
    mcr p15, 0, r0, c2, c0, 0
    mov r0, #2
    mcr p15, 0, r0, c3, c0, 0
    ldr r0, =CP15_INSTRUCTION_ACCESS_PERMISSIONS
    mcr p15, 0, r0, c5, c0, 3
    ldr r0, =CP15_DATA_ACCESS_PERMISSIONS
    mcr p15, 0, r0, c5, c0, 2
    mrc p15, 0, r0, c1, c0, 0
    ldr r1, =0x5707d
    orr r0, r0, r1
    mcr p15, 0, r0, c1, c0, 0
    bx lr
}
