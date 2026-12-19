#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuPalette* MenuPalette::create(const u16* colors, int color_count)
{
    MenuPalette* pal = (MenuPalette*)menu_mem_alloc(0, sizeof(MenuPalette));
    pal->colors = colors;
    pal->color_count = color_count;
    pal->reserved = 0;
    return pal;
}
