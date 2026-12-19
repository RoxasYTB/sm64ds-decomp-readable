#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007Palette *Ov007Palette::create(const u16 *colors, int color_count) {
    Ov007Palette *pal = (Ov007Palette *)menu_mem_alloc(0, sizeof(Ov007Palette));
    pal->colors = colors;
    pal->color_count = color_count;
    pal->reserved = 0;
    return pal;
}
