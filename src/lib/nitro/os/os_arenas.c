#include "base_types.h"
#include "nitro/os/os_protection_region.h"
#include "nitro/hw/memory_map_tcm.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/os/os_console_type.h"

#define OS_ARENA_MAIN 0
#define OS_ARENA_MAINEX 2
#define OS_ARENA_ITCM 3
#define OS_ARENA_DTCM 4
#define OS_ARENA_SHARED 5
#define OS_ARENA_WRAM_MAIN 6

#define OSi_MAIN_ARENA_HI_DEFAULT (HW_MAIN_MEM + 0x003c0000)

#define OSi_ARENA_LO ((unsigned int *)HW_ARENA_INFO_BUF)
#define OSi_ARENA_HI ((unsigned int *)(HW_ARENA_INFO_BUF + 9 * sizeof(unsigned int)))

extern void SDK_IRQ_STACKSIZE(void);
extern void SDK_SYS_STACKSIZE(void);
extern void SDK_MAIN_ARENA_LO(void);
extern void SDK_SECTION_ARENA_ITCM_START(void);
extern void SDK_SECTION_ARENA_DTCM_START(void);

extern unsigned int OSi_Initialized;

unsigned int OS_GetArenaHi(int id);
unsigned int OS_GetArenaLo(int id);
unsigned int OS_GetInitArenaHi(int id);
unsigned int OS_GetInitArenaLo(int id);
void OS_SetArenaHi(int id, unsigned int new_hi);
void OS_SetArenaLo(int id, unsigned int new_lo);

void OS_InitArena(void)
{
    if (OSi_Initialized != 0)
        return;
    OSi_Initialized = 1;
    OS_SetArenaHi(OS_ARENA_MAIN, OS_GetInitArenaHi(OS_ARENA_MAIN));
    OS_SetArenaLo(OS_ARENA_MAIN, OS_GetInitArenaLo(OS_ARENA_MAIN));
    OS_SetArenaLo(OS_ARENA_MAINEX, 0);
    OS_SetArenaHi(OS_ARENA_MAINEX, 0);
    OS_SetArenaHi(OS_ARENA_ITCM, OS_GetInitArenaHi(OS_ARENA_ITCM));
    OS_SetArenaLo(OS_ARENA_ITCM, OS_GetInitArenaLo(OS_ARENA_ITCM));
    OS_SetArenaHi(OS_ARENA_DTCM, OS_GetInitArenaHi(OS_ARENA_DTCM));
    OS_SetArenaLo(OS_ARENA_DTCM, OS_GetInitArenaLo(OS_ARENA_DTCM));
    OS_SetArenaHi(OS_ARENA_SHARED, OS_GetInitArenaHi(OS_ARENA_SHARED));
    OS_SetArenaLo(OS_ARENA_SHARED, OS_GetInitArenaLo(OS_ARENA_SHARED));
    OS_SetArenaHi(OS_ARENA_WRAM_MAIN, OS_GetInitArenaHi(OS_ARENA_WRAM_MAIN));
    OS_SetArenaLo(OS_ARENA_WRAM_MAIN, OS_GetInitArenaLo(OS_ARENA_WRAM_MAIN));
}

void OS_InitArenaEx(void)
{
    if ((OS_GetConsoleType() & OS_CONSOLE_SIZE_MASK) != OS_CONSOLE_SIZE_8MB)
        return;
    OS_SetArenaHi(OS_ARENA_MAINEX, OS_GetInitArenaHi(OS_ARENA_MAINEX));
    OS_SetArenaLo(OS_ARENA_MAINEX, OS_GetInitArenaLo(OS_ARENA_MAINEX));
    OS_SetProtectionRegion1(0x200002d);
}

unsigned int OS_GetArenaHi(int id)
{
    return OSi_ARENA_HI[id];
}

unsigned int OS_GetArenaLo(int id)
{
    return OSi_ARENA_LO[id];
}

unsigned int OS_GetInitArenaHi(int id)
{
    switch (id) {
        case OS_ARENA_MAIN:
            return OSi_MAIN_ARENA_HI_DEFAULT;
        case OS_ARENA_MAINEX:
            return HW_MAIN_MEM_DEBUGGER;
        case OS_ARENA_ITCM:
            return HW_ITCM_END;
        case OS_ARENA_DTCM: {
            u32 irq_stack_lo = (u32)HW_DTCM_IRQ_STACK_END - (s32)SDK_IRQ_STACKSIZE;
            u32 sys_stack_lo;

            if (!(s32)SDK_SYS_STACKSIZE) {
                sys_stack_lo = HW_DTCM;
                if (sys_stack_lo < (u32)SDK_SECTION_ARENA_DTCM_START) {
                    sys_stack_lo = (u32)SDK_SECTION_ARENA_DTCM_START;
                }
            } else if ((s32)SDK_SYS_STACKSIZE < 0) {
                sys_stack_lo = HW_DTCM - (s32)SDK_SYS_STACKSIZE;
            } else {
                sys_stack_lo = irq_stack_lo - (s32)SDK_SYS_STACKSIZE;
            }
            return sys_stack_lo;
        }
        case OS_ARENA_SHARED:
            return HW_RED_RESERVED;
        case OS_ARENA_WRAM_MAIN:
            return HW_WRAM;
        default:
            return 0;
    }
}

unsigned int OS_GetInitArenaLo(int id)
{
    switch (id) {
        case OS_ARENA_MAIN:
            return (u32)SDK_MAIN_ARENA_LO;
        case OS_ARENA_MAINEX:
            return HW_MAIN_MEM_END;
        case OS_ARENA_ITCM:
            return (u32)SDK_SECTION_ARENA_ITCM_START;
        case OS_ARENA_DTCM:
            return (u32)SDK_SECTION_ARENA_DTCM_START;
        case OS_ARENA_SHARED:
            return HW_MAIN_MEM_SHARED;
        case OS_ARENA_WRAM_MAIN:
            return HW_WRAM;
    }
    return 0;
}

void OS_SetArenaHi(int id, unsigned int new_hi)
{
    OSi_ARENA_HI[id] = new_hi;
}

void OS_SetArenaLo(int id, unsigned int new_lo)
{
    OSi_ARENA_LO[id] = new_lo;
}

void* OS_AllocFromArenaLo(int id, unsigned int size, unsigned int align)
{
    unsigned int ptr = OS_GetArenaLo(id);
    unsigned int arena_lo, arena_hi;
    if (ptr == 0)
        return 0;
    arena_lo = (ptr + align - 1) & ~(align - 1);
    arena_hi = arena_lo + size;
    arena_hi = (arena_hi + align - 1) & ~(align - 1);
    if (arena_hi > OS_GetArenaHi(id))
        return 0;
    OS_SetArenaLo(id, arena_hi);
    return (void*)arena_lo;
}
