//cpp
#include "nitro/gx/gxcommon.h"
#include "Ov007SpriteBank.h"
enum { FLIP_HORIZONTAL = 0x10000000, FLIP_VERTICAL = 0x20000000, FLIP_BOTH = 0x30000000 };
// Keep mode membership integer-valued; mwcc otherwise shares C++ bool tests.
static inline int HasOamFlip(int mode, int axis) {
    int singleAxis = mode == axis ? 1 : 0;
    int bothAxes = mode == FLIP_BOTH ? 1 : 0;
    return singleAxis | bothAxes;
}
// Retain the configured address-named export while its callers are reconstructed.
extern "C" {
extern unsigned short gObjWidthTable[][4];
extern unsigned short gObjHeightTable[][4];

/* Writes one cell OAM entry to dst at its offset plus (xoff, yoff): mirrors
 * a non-affine entry per `flip` (the gObjWidthTable/gObjHeightTable tables give the OBJ width
 * and height), sets the affine matrix when affineIdx >= 0, the priority
 * and the mosaic bit. */
void Oam_WriteCellEntry(GXOamAttr *dst, const Ov007CellEntry *src, int xoff, int yoff,
                         unsigned char prio, int flip, int mosaic, int affineIdx) {
    unsigned short attr0;
    unsigned short attr1;
    unsigned short attr2;
    unsigned short ty;
    unsigned short tx;
    int x;
    int y;
    int size;
    int shape;
    int sy;
    int sx;

    attr0 = src->attr0;
    attr1 = src->attr1;
    tx = attr1 << 7;
    ty = attr0 << 8;
    x = tx >> 7;
    y = ty >> 8;
    size = attr1 >> 14;
    shape = attr0 >> 14;
    attr2 = src->attr2;

    if (!(attr0 & OAM_ATTR0_AFFINE) && flip != 0) {
        if (HasOamFlip(flip, FLIP_HORIZONTAL)) {
            x = -(x + gObjWidthTable[shape][size]);
            attr1 = (attr1 & ~OAM_ATTR1_FLIP_H) | (~attr1 & OAM_ATTR1_FLIP_H);
        }
        if (HasOamFlip(flip, FLIP_VERTICAL)) {
            y = -(y + gObjHeightTable[shape][size]);
            attr1 = (attr1 & ~OAM_ATTR1_FLIP_V) | (~attr1 & OAM_ATTR1_FLIP_V);
        }
    }

    dst->attr0 = attr0;
    dst->attr1 = attr1;
    dst->attr2 = attr2;

    if (affineIdx >= 0) {
        dst->attr01 = (dst->attr01 & OAM_KEEP_ALL_BUT_AFFINE) | OAM_ATTR0_AFFINE | (affineIdx << OAM_AFFINE_INDEX_SHIFT_IN_ATTR01);
    }
    sy = y + yoff;
    sx = x + xoff;
    dst->attr01 = (dst->attr01 & OAM_KEEP_ALL_BUT_POSITION) | (sy & OAM_Y_MASK) | ((sx & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01);
    dst->attr2 = (dst->attr2 & ~OAM_ATTR2_PRIORITY_MASK) | (prio << OAM_ATTR2_PRIORITY_SHIFT);
    if (mosaic) {
        dst->attr01 |= OAM_ATTR0_MOSAIC;
    } else {
        dst->attr01 &= ~OAM_ATTR0_MOSAIC;
    }
}
}
