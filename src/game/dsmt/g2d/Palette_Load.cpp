#include "nitro/gx/gx_load.h"
#include "Ov007Display.h"

void Palette_Load(Ov007Palette *pal, int target, unsigned int row, int skip) {
    unsigned int offset = row << 5;
    unsigned int size = (pal->colorCount - skip) << 1;
    switch (target) {
    case PALETTE_TARGET_MAIN_OBJ:
        GX_LoadOBJPltt((const char *)pal->colors + skip, offset, size);
        break;
    case PALETTE_TARGET_MAIN_BG:
        GX_LoadBGPltt((const char *)pal->colors + skip, offset, size);
        break;
    case PALETTE_TARGET_SUB_OBJ:
        GXS_LoadOBJPltt((const char *)pal->colors + skip, offset, size);
        break;
    case PALETTE_TARGET_SUB_BG:
        GXS_LoadBGPltt((const char *)pal->colors + skip, offset, size);
        break;
    }
}
