#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

#pragma long_calls on

void light_free(void *block) {
    menu_mem_free(block);
}
