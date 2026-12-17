//cpp
/* OS arenas (the Nitro SDK's os_arena.c), arm9 .text 0x02058cd0..0x02059040.
 *
 * pret/pokediamond's NitroSDK OS_arena.c defines, in this order:
 * OS_InitArena, OS_InitArenaEx, OS_GetArenaHi, OS_GetArenaLo,
 * OS_GetInitArenaHi, OS_GetInitArenaLo, OS_SetArenaHi, OS_SetArenaLo,
 * OS_AllocFromArenaLo, OS_AllocFromArenaHi. mwccarm defers C bodies and emits
 * them in reverse, so the ROM runs bottom-up from OS_AllocFromArenaLo at
 * 0x02058cd0 to OS_InitArena at 0x02058f28. Nothing calls
 * OS_AllocFromArenaHi, so the linker dropped it.
 *
 * The arena bounds live in the OSArenaInfo block shared with the ARM7
 * (HW_ARENA_INFO_BUF): lo[9], then hi[9].
 *
 * This SDK is older than pret's. Its OS_InitArenaEx sets up the main-ex
 * arena only on an 8 MB console and opens protection region 1 over it; its
 * OS_GetInitArenaLo / OS_GetInitArenaHi return the bounds the hardware and the
 * link give: fixed memory-map addresses, and the lcf's SDK_MAIN_ARENA_LO and
 * SDK_SECTION_ARENA_*_START, where main and its overlays, the ITCM and the DTCM end.
 */
#include "types.h"
#include "nitro/os/protectionRegion.h"
#include "nitro/hw/mmap_tcm.h"
#include "nitro/hw/mmap_shared.h"
#include "nitro/os/emulator.h"

/* OSArenaId */
#define OS_ARENA_MAIN 0
#define OS_ARENA_MAINEX 2
#define OS_ARENA_ITCM 3
#define OS_ARENA_DTCM 4
#define OS_ARENA_SHARED 5
#define OS_ARENA_WRAM_MAIN 6

/* This SDK's main arena ceiling (the game maps its DTCM at the same address). */
#define OSi_MAIN_ARENA_HI_DEFAULT (HW_MAIN_MEM + 0x003c0000)

#define OSi_ARENA_LO ((unsigned int *)HW_ARENA_INFO_BUF)
#define OSi_ARENA_HI ((unsigned int *)(HW_ARENA_INFO_BUF + 9 * sizeof(unsigned int)))

extern "C" {

/* NitroSDK linker constants: the address is the value (the LCF assigns
 * SDK_SYS_STACKSIZE = 0 and SDK_IRQ_STACKSIZE = 0x600). */
extern void SDK_IRQ_STACKSIZE(void);
extern void SDK_SYS_STACKSIZE(void);
/* ...and the arena starts the LCF defines (tools/modbuild/lcfsyms.py). */
extern void SDK_MAIN_ARENA_LO(void);
extern void SDK_SECTION_ARENA_ITCM_START(void);
extern void SDK_SECTION_ARENA_DTCM_START(void);

extern unsigned int OSi_Initialized;

unsigned int OS_GetArenaHi(int id);
unsigned int OS_GetArenaLo(int id);
unsigned int OS_GetInitArenaHi(int id);
unsigned int OS_GetInitArenaLo(int id);
void OS_SetArenaHi(int id, unsigned int newHi);
void OS_SetArenaLo(int id, unsigned int newLo);

void OS_InitArena(void) {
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

void OS_InitArenaEx(void) {
    if ((OS_GetConsoleType() & OS_CONSOLE_SIZE_MASK) != OS_CONSOLE_SIZE_8MB)
        return;
    OS_SetArenaHi(OS_ARENA_MAINEX, OS_GetInitArenaHi(OS_ARENA_MAINEX));
    OS_SetArenaLo(OS_ARENA_MAINEX, OS_GetInitArenaLo(OS_ARENA_MAINEX));
    OS_SetProtectionRegion1(0x200002d); /* main RAM, 8 MB, enabled */
}

unsigned int OS_GetArenaHi(int id) {
    return OSi_ARENA_HI[id];
}

unsigned int OS_GetArenaLo(int id) {
    return OSi_ARENA_LO[id];
}

unsigned int OS_GetInitArenaHi(int id) {
    switch (id) {
    case OS_ARENA_MAIN:
        return OSi_MAIN_ARENA_HI_DEFAULT;
    case OS_ARENA_MAINEX:
        return HW_MAIN_MEM_DEBUGGER;
    case OS_ARENA_ITCM:
        return HW_ITCM_END;
    case OS_ARENA_DTCM: {
        u32 irqStackLo = (u32)HW_DTCM_IRQ_STACK_END - (s32)SDK_IRQ_STACKSIZE;
        u32 sysStackLo;

        if (!(s32)SDK_SYS_STACKSIZE) {
            sysStackLo = HW_DTCM;
            if (sysStackLo < (u32)SDK_SECTION_ARENA_DTCM_START) {
                sysStackLo = (u32)SDK_SECTION_ARENA_DTCM_START;
            }
        } else if ((s32)SDK_SYS_STACKSIZE < 0) {
            sysStackLo = HW_DTCM - (s32)SDK_SYS_STACKSIZE;
        } else {
            sysStackLo = irqStackLo - (s32)SDK_SYS_STACKSIZE;
        }
        return sysStackLo;
    }
    case OS_ARENA_SHARED:
        return HW_RED_RESERVED;
    case OS_ARENA_WRAM_MAIN:
        return HW_WRAM;
    default:
        return 0;
    }
}

unsigned int OS_GetInitArenaLo(int id) {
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

void OS_SetArenaHi(int id, unsigned int newHi) {
    OSi_ARENA_HI[id] = newHi;
}

void OS_SetArenaLo(int id, unsigned int newLo) {
    OSi_ARENA_LO[id] = newLo;
}

void *OS_AllocFromArenaLo(int id, unsigned int size, unsigned int align) {
    unsigned int ptr = OS_GetArenaLo(id);
    unsigned int arenaLo, arenaHi;
    if (ptr == 0)
        return 0;
    arenaLo = (ptr + align - 1) & ~(align - 1);
    arenaHi = arenaLo + size;
    arenaHi = (arenaHi + align - 1) & ~(align - 1);
    if (arenaHi > OS_GetArenaHi(id))
        return 0;
    OS_SetArenaLo(id, arenaHi);
    return (void *)arenaLo;
}

} // extern "C"
