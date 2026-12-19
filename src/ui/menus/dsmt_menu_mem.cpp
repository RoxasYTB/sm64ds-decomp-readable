#include "nitro/mi/memory.h"
#include "nitro/os/alloc.h"

typedef int (*Ov007QueryHook)(void);
typedef void (*Ov007FreeHook)(void *);
typedef void *(*Ov007AllocHook)(unsigned int size);

Ov007QueryHook gMenuMaxAllocSizeHook;
extern Ov007FreeHook gMenuFreeHook;
extern Ov007AllocHook gMenuAllocHook;

void *MenuMem_DefaultAlloc(unsigned int size) {
    return OS_AllocFromHeap(0, -1, size);
}

void MenuMem_DefaultFree(void *ptr) {
    OS_FreeToHeap(0, -1, ptr);
}

void MenuMem_SetAllocHook(int v) {
    gMenuAllocHook = reinterpret_cast<Ov007AllocHook>(v);
}

void MenuMem_SetFreeHook(int v) {
    gMenuFreeHook = reinterpret_cast<Ov007FreeHook>(v);
}

void MenuMem_SetMaxAllocSizeHook(int v) {
    gMenuMaxAllocSizeHook = reinterpret_cast<Ov007QueryHook>(v);
}

extern "C" void *MenuMem_Alloc(const char *name, int size) {
    return gMenuAllocHook(size);
}

#define MENUMEM_BLOCK_FILL_MASK 0x1f

#define MENUMEM_SIZE_MOD4_HALFWORD 2
#define MENUMEM_SIZE_MOD4_ODD      3

extern "C" void *MenuMem_AllocClear(const char *name, int n) {
    int *r = (int *)MenuMem_Alloc(name, n);
    volatile unsigned short v16;
    volatile unsigned v32;
    volatile int vint;
    switch (n - (n & ~3)) {
    case 0:
        if (n - (n & ~MENUMEM_BLOCK_FILL_MASK) != 0) {
            v32 = 0;
            MI_CpuFillFast(r, v32, n);
        } else {
            vint = 0;
            MI_CpuFill32(r, vint, n);
        }
        break;
    case MENUMEM_SIZE_MOD4_HALFWORD:
        v16 = 0;
        MI_CpuFill16(r, v16, n);
        break;
    case 1:
    case MENUMEM_SIZE_MOD4_ODD:
        MI_CpuClear8(r, n);
        break;
    }
    return r;
}

extern "C" void MenuMem_Free(void *self) {
    gMenuFreeHook(self);
}

extern "C" int MenuMem_GetMaxAllocSize(void) {
    if (gMenuMaxAllocSizeHook == 0)
        return 0;
    return gMenuMaxAllocSizeHook();
}

Ov007FreeHook gMenuFreeHook = MenuMem_DefaultFree;
Ov007AllocHook gMenuAllocHook = MenuMem_DefaultAlloc;
