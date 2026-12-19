#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"

#define CHAR_TILE_BYTES_4BPP 0x20
#define CHAR_TILE_BYTES_8BPP 0x40

void Ov007CharRecord::load(int target, unsigned int offset)
{
    unsigned int tile_size = is8bpp == 0 ? CHAR_TILE_BYTES_4BPP : CHAR_TILE_BYTES_8BPP;
    unsigned int size = (unsigned int)width * height * tile_size;
    switch (target) {
        case CHAR_TARGET_MAIN_OBJ:
            GX_LoadOBJ(tiles, offset, size);
            break;
        case CHAR_TARGET_MAIN_BG0:
            GX_LoadBG0Char(tiles, offset, size);
            break;
        case CHAR_TARGET_MAIN_BG1:
            GX_LoadBG1Char(tiles, offset, size);
            break;
        case CHAR_TARGET_MAIN_BG2:
            GX_LoadBG2Char(tiles, offset, size);
            break;
        case CHAR_TARGET_MAIN_BG3:
            GX_LoadBG3Char(tiles, offset, size);
            break;
        case CHAR_TARGET_SUB_OBJ:
            GXS_LoadOBJ(tiles, offset, size);
            break;
        case CHAR_TARGET_SUB_BG0:
            GXS_LoadBG0Char(tiles, offset, size);
            break;
        case CHAR_TARGET_SUB_BG1:
            GXS_LoadBG1Char(tiles, offset, size);
            break;
        case CHAR_TARGET_SUB_BG2:
            GXS_LoadBG2Char(tiles, offset, size);
            break;
        case CHAR_TARGET_SUB_BG3:
            GXS_LoadBG3Char(tiles, offset, size);
            break;
    }
}
