#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_allocator.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_memory_pool.h"

Ov007QueryHook g_menu_max_alloc_size_hook;

void* menu_mem_default_alloc(unsigned int size)
{
    return OS_AllocFromHeap(0, -1, size);
}

void menu_mem_default_free(void* ptr)
{
    OS_FreeToHeap(0, -1, ptr);
}

void menu_mem_set_alloc_hook(int v)
{
    g_menu_alloc_hook = reinterpret_cast<Ov007AllocHook>(v);
}

void menu_mem_set_free_hook(int v)
{
    g_menu_free_hook = reinterpret_cast<Ov007FreeHook>(v);
}

void menu_mem_set_max_alloc_size_hook(int v)
{
    g_menu_max_alloc_size_hook = reinterpret_cast<Ov007QueryHook>(v);
}

void* menu_mem_alloc(const char* name, int size)
{
    return g_menu_alloc_hook(size);
}

#define MENUMEM_BLOCK_FILL_MASK 0x1f

#define MENUMEM_SIZE_MOD4_HALFWORD 2
#define MENUMEM_SIZE_MOD4_ODD      3

void* menu_mem_alloc_clear(const char* name, int n)
{
    int* r = (int*)menu_mem_alloc(name, n);
    volatile unsigned short zero16;
    volatile unsigned zero32;
    volatile int vint;
    switch (n - (n & ~3)) {
        case 0:
            if (n - (n & ~MENUMEM_BLOCK_FILL_MASK) != 0) {
                zero32 = 0;
                MI_CpuFillFast(r, zero32, n);
            } else {
                vint = 0;
                MI_CpuFill32(r, vint, n);
            }
            break;
        case MENUMEM_SIZE_MOD4_HALFWORD:
            zero16 = 0;
            MI_CpuFill16(r, zero16, n);
            break;
        case 1:
        case MENUMEM_SIZE_MOD4_ODD:
            MI_CpuClear8(r, n);
            break;
    }
    return r;
}

void menu_mem_free(void* self)
{
    g_menu_free_hook(self);
}

int menu_mem_get_max_alloc_size(void)
{
    if (g_menu_max_alloc_size_hook == 0)
        return 0;
    return g_menu_max_alloc_size_hook();
}

Ov007FreeHook g_menu_free_hook = menu_mem_default_free;
Ov007AllocHook g_menu_alloc_hook = menu_mem_default_alloc;
