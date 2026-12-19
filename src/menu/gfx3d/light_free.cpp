#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

#pragma long_calls on

void Light_Free(void *block) {
    MenuMem_Free(block);
}
