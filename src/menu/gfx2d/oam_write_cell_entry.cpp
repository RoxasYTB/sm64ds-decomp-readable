#include "nitro/gx/gx_shared.h"
#include "menu/gfx2d/sprite_bank.h"
#include "menu/gfx2d/gfx2d.h"
enum {
    FLIP_HORIZONTAL = 0x10000000,
    FLIP_VERTICAL = 0x20000000,
    FLIP_BOTH = 0x30000000
};
static inline int has_oam_flip(int mode, int axis)
{
    int singleAxis = mode == axis ? 1 : 0;
    int both_axes = mode == FLIP_BOTH ? 1 : 0;
    return singleAxis | both_axes;
}

void oam_write_cell_entry(
        GXOamAttr* dst,
        const MenuCellEntry* src,
        int xoff,
        int yoff,
        unsigned char prio,
        int flip,
        int mosaic,
        int affine_idx
)
{
    unsigned short attr0;
    unsigned short attr1;
    unsigned short attr2;
    unsigned short tile_y_bits;
    unsigned short tile_x_bits;
    int x;
    int y;
    int size;
    int shape;
    int sy;
    int sx;

    attr0 = src->attr0;
    attr1 = src->attr1;
    tile_x_bits = attr1 << 7;
    tile_y_bits = attr0 << 8;
    x = tile_x_bits >> 7;
    y = tile_y_bits >> 8;
    size = attr1 >> 14;
    shape = attr0 >> 14;
    attr2 = src->attr2;

    if (!(attr0 & OAM_ATTR0_AFFINE) && flip != 0) {
        if (has_oam_flip(flip, FLIP_HORIZONTAL)) {
            x = -(x + g_obj_width_table[shape][size]);
            attr1 = (attr1 & ~OAM_ATTR1_FLIP_H) | (~attr1 & OAM_ATTR1_FLIP_H);
        }
        if (has_oam_flip(flip, FLIP_VERTICAL)) {
            y = -(y + g_obj_height_table[shape][size]);
            attr1 = (attr1 & ~OAM_ATTR1_FLIP_V) | (~attr1 & OAM_ATTR1_FLIP_V);
        }
    }

    dst->attr0 = attr0;
    dst->attr1 = attr1;
    dst->attr2 = attr2;

    if (affine_idx >= 0) {
        dst->attr01 = (dst->attr01 & OAM_KEEP_ALL_BUT_AFFINE) | OAM_ATTR0_AFFINE
                | (affine_idx << OAM_AFFINE_INDEX_SHIFT_IN_ATTR01);
    }
    sy = y + yoff;
    sx = x + xoff;
    dst->attr01 = (dst->attr01 & OAM_KEEP_ALL_BUT_POSITION) | (sy & OAM_Y_MASK)
            | ((sx & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01);
    dst->attr2 = (dst->attr2 & ~OAM_ATTR2_PRIORITY_MASK) | (prio << OAM_ATTR2_PRIORITY_SHIFT);
    if (mosaic) {
        dst->attr01 |= OAM_ATTR0_MOSAIC;
    } else {
        dst->attr01 &= ~OAM_ATTR0_MOSAIC;
    }
}
