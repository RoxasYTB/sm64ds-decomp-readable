#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

#pragma long_calls on

void palette_buf_free(void* block)
{
    menu_mem_free(block);
}
