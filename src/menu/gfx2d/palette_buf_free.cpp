#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

#pragma long_calls on

void PaletteBuf_Free(void *block) {
    MenuMem_Free(block);
}
