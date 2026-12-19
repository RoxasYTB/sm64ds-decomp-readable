#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuCharRecord* MenuCharRecord::create(const void* tiles, int width, int height, int is8bpp)
{
    MenuCharRecord* char_record = (MenuCharRecord*)menu_mem_alloc(0, sizeof(MenuCharRecord));
    char_record->tiles = tiles;
    char_record->width = width;
    char_record->height = height;
    char_record->is8bpp = is8bpp;
    char_record->reserved = 0;
    return char_record;
}
