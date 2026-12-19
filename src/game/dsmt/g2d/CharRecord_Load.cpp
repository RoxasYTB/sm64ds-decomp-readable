//cpp
#include "nitro/gx/gx_load.h"
#include "Ov007Display.h"

#define CHAR_TILE_BYTES_4BPP 0x20 /* an 8x8 tile of 16 colours */
#define CHAR_TILE_BYTES_8BPP 0x40

/* Copies a character record's tiles to `offset` in one VRAM target: 0..4
 * the main engine's OBJ, BG0, BG1, BG2 and BG3 characters, 5..9 the sub
 * engine's. */
void CharRecord_Load(Ov007CharRecord *rec, int target, unsigned int offset) {
    unsigned int tileSize = rec->is8bpp == 0 ? CHAR_TILE_BYTES_4BPP : CHAR_TILE_BYTES_8BPP;
    unsigned int size = (unsigned int)rec->width * rec->height * tileSize;
    switch (target) {
    case CHAR_TARGET_MAIN_OBJ:
        GX_LoadOBJ(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_MAIN_BG0:
        GX_LoadBG0Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_MAIN_BG1:
        GX_LoadBG1Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_MAIN_BG2:
        GX_LoadBG2Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_MAIN_BG3:
        GX_LoadBG3Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_SUB_OBJ:
        GXS_LoadOBJ(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_SUB_BG0:
        GXS_LoadBG0Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_SUB_BG1:
        GXS_LoadBG1Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_SUB_BG2:
        GXS_LoadBG2Char(rec->tiles, offset, size);
        break;
    case CHAR_TARGET_SUB_BG3:
        GXS_LoadBG3Char(rec->tiles, offset, size);
        break;
    }
}
