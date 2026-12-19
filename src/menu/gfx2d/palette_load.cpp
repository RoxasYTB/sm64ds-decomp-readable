#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007Palette::load(int target, unsigned int row, int skip)
{
    unsigned int offset = row << 5;
    unsigned int size = (color_count - skip) << 1;
    switch (target) {
        case PALETTE_TARGET_MAIN_OBJ:
            GX_LoadOBJPltt((const char*)colors + skip, offset, size);
            break;
        case PALETTE_TARGET_MAIN_BG:
            GX_LoadBGPltt((const char*)colors + skip, offset, size);
            break;
        case PALETTE_TARGET_SUB_OBJ:
            GXS_LoadOBJPltt((const char*)colors + skip, offset, size);
            break;
        case PALETTE_TARGET_SUB_BG:
            GXS_LoadBGPltt((const char*)colors + skip, offset, size);
            break;
    }
}
