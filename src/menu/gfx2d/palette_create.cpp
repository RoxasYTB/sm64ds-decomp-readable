#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007Palette *Ov007Palette::Create(const u16 *colors, int colorCount) {
    Ov007Palette *pal = (Ov007Palette *)MenuMem_Alloc(0, sizeof(Ov007Palette));
    pal->colors = colors;
    pal->colorCount = colorCount;
    pal->reserved = 0;
    return pal;
}
