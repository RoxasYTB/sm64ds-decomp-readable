#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void bg_list_free(void* block)
{
    menu_mem_free(block);
}
