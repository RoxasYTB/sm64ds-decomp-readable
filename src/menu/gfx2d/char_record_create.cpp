#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuCharRecord* MenuCharRecord::create(const void* tiles, int width, int height, int is8bpp)
{
    MenuCharRecord* rec = (MenuCharRecord*)menu_mem_alloc(0, sizeof(MenuCharRecord));
    rec->tiles = tiles;
    rec->width = width;
    rec->height = height;
    rec->is8bpp = is8bpp;
    rec->reserved = 0;
    return rec;
}
