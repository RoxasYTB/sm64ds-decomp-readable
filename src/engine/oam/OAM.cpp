//cpp
/* arm9/OAM -- the sprite/OAM manager, 13 functions.
 *
 * OAM is not polymorphic (no RTTI, no vtable, no ctor/dtor -- include/OAM.h):
 * every member is static, the two OAM staging buffers and their counters
 * included, so the key-function/vtable partition rules never engage. The run is
 * contiguous and exhaustive: bounded below by OamAnimation_Update and above by
 * dPa_c::level_c::cutTable. OamAnimation::Init, which arms an animation
 * player from a {frames, count} pair, opens the run.
 *
 * Source order is ROM-ascending under `#pragma defer_codegen off` -- the
 * deferred default would read optimization pragmas last-wins at end of file
 * and this member needs a positional bracket: the 10-arg Render keeps its
 * opt_propagation off, and the bracket restores `on` so the rest of the
 * file gets the default. opt_loop_invariants is off for the whole file.
 *
 * The bodies read and write OAM records as NitroSDK's GXOamAttr: the
 * attribute bitfields for the fields they extract, attr01 and attr2 for the
 * words they compose, and the two staging buffers are GXOamAttr arrays.
 * Shared OamAttr (4 x u16) stays the parameter type on the member
 * signatures, which the mangled names fix; each body binds GXOamAttr in one
 * cast.
 *
 * deslop leftovers:
 * - GetObjWidth/GetObjHeight read single bytes out of the stride-4
 *   slots in sObjWidths/sObjHeights, and the double cast is
 *   load-bearing.
 */

#pragma defer_codegen off
/* Render needs loop-invariant motion off (see there); every other member
 * compiles the same either way, so it is a file-wide setting. */
#pragma opt_loop_invariants off

#include "types.h"
#include "OAM.h"
#include "OamAttr.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gxcommon.h"
#include "nitro/gx/gx.h"
#include "OamAnimation.h"
#include "nitro/os/cache.h"

#include "Matrix2x2.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/mi/memory.h"
#include "nitro/gx/gx_load.h"

#define OAM_ENTRIES_PER_AFFINE 4 /* an affine matrix group spans four OAM entries */


#define OAM_NUM_ENTRIES 128   /* the hardware OAM holds 128 sprites... */
#define OAM_BYTES       0x400 /* ...of 8 bytes each (attr0-2 and a rotation word) */
/* the attr01 word is attr0 | attr1 << 16 */
#define OAM_ATTR01_FLIP_H 0x10000000 /* attr1 bit 12 */
#define OAM_ATTR01_FLIP_V 0x20000000 /* attr1 bit 13 */
#define OAM_ATTR0_ROTSCALE 0x100     /* attr0 bit 8: rotation/scaling */
#define OAM_ATTR0_DOUBLE   0x200     /* attr0 bit 9: with rot/scale, the double-size box */

/* The OAM table and the screen the sprites are clipped to. */
#define OAM_NUM_ATTRS     128
#define OAM_SCREEN_WIDTH  0x100
#define OAM_SCREEN_HEIGHT 0xc0
/* attr0|attr1 << 16 bits (GX_OAM_ATTR01_*). */
#define OAM_ATTR01_AFFINE          0x100 /* rotation/scaling */
#define OAM_ATTR01_AFFINE_DOUBLE   0x300 /* ...with the double-size box */
#define OAM_ATTR01_HFLIP           0x10000000
#define OAM_ATTR01_VFLIP           0x20000000
#define OAM_ATTR01_FLIP_MASK       0x30000000
#define OAM_ATTR01_SHAPE_SIZE_MASK 0xc000c000
#define OAM_ATTR01_OFFSCREEN       0xc0 /* y 192: an unused entry, below the screen */
#define OAM_ATTR0_Y_MASK           0xff  /* attr0's y */
#define OAM_ATTR1_X_MASK           0x1ff /* attr1's 9-bit x... */
#define OAM_X_NEGATIVE             0x100 /* ...negative from here on */
#define OAM_X_RANGE                0x200
#define OAM_MODE_BITMAP            3     /* GX_OAM_MODE_BITMAPOBJ: no colour-mode bit */
#define OAM_TABLE_SIZE             0x400 /* OAM_NUM_ATTRS entries of 8 bytes */

extern u8 gOamMainScreenOnly[]; /* sub-OAM suppress flag / single-buffer select */
/* OBJ width, then height. Each row is stride 4. */
extern const unsigned char sObjWidths[12] = {
    8, 16, 32, 64, 16, 32, 32, 64, 8, 8, 16, 32,
};
extern const unsigned char sObjHeights[12] = {
    8, 16, 32, 64, 8, 8, 16, 32, 16, 32, 32, 64,
};

extern "C" {
int OamAnimation_Restart(OamAnimation *anim);
}

/* -------------------------------------------------------------------------- */

void OamAnimation::Init(int *src, int screen, int loops, u8 enabled, u8 affine) {
    this->frames = (const OamAnimFrame *)src[0];
    this->frameCount = src[1];
    OamAnimation_Restart(this);
    this->palette = -1;
    this->priority = -1;
    this->scaleX = FX32_CONST(1.0);
    this->scaleY = FX32_CONST(1.0);
    this->rotation = 0;
    this->loops = loops;
    this->enabled = enabled;
    this->affine = affine;
    this->screen = screen;
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 1 -- OAM::LoadAffineParams(OamAttr *, int *, Matrix2x2 *) */

/* Write a 2x2 matrix into the four consecutive entries an affine slot spans
 * (attr3 of each, in 8.8 fixed point). Inline, not open-coded: the ROM
 * re-reads mtx->m00 here instead of reusing the load the search made, which
 * is what an inlined callee's fresh parameter does. */
static inline void SetAffineParams(OamAttr *oam, const Matrix2x2 *mtx) {
    oam[0].attr3 = mtx->m00 >> 4;
    oam[1].attr3 = mtx->m01 >> 4;
    oam[2].attr3 = mtx->m10 >> 4;
    oam[3].attr3 = mtx->m11 >> 4;
}

int OAM::LoadAffineParams(OamAttr *oam, int *count, Matrix2x2 *mtx)
{
    /* Find an existing affine slot holding this matrix, or append one, and
     * return its index. The stride of 4 is not arbitrary: an affine matrix's
     * four coefficients are interleaved across four CONSECUTIVE entries,
     * which is exactly why this function strides `i += 4` and touches only
     * attr3. */
    u16 pa = mtx->m00 >> 4;
    u16 pb = mtx->m01 >> 4;
    u16 pc = mtx->m10 >> 4;
    u16 pd = mtx->m11 >> 4;
    int i;

    for (i = 0; i < *count; i += OAM_ENTRIES_PER_AFFINE) {
        if (pa == (oam + i)[0].attr3 && pb == (oam + i)[1].attr3 && pc == (oam + i)[2].attr3 &&
            pd == (oam + i)[3].attr3)
            return i >> 2;
    }
    if (*count >= OAM_NUM_ATTRS)
        return -1;
    SetAffineParams(&oam[*count], mtx);

    int slot = *count >> 2;
    *count += OAM_ENTRIES_PER_AFFINE;
    return slot;
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 2 -- OAM::GetObjHeight(int, int) */
u8 OAM::GetObjHeight(int shape, int sizeBits)
{
    /* The twin over the height table, 12 bytes past the width table -- one
     * row of four entries further on. */
    return *(unsigned char *)&((int *)(sObjHeights + sizeBits))[shape];
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 3 -- OAM::GetObjWidth(int, int) */
u8 OAM::GetObjWidth(int shape, int sizeBits)
{
    /* OBJ shape (square / wide / tall) and size bits together pick one of
     * twelve widths. `sizeBits` is a BYTE offset added before the `[shape]`
     * index; the entry is then read as a single byte out of a stride-4 slot. */
    return *(unsigned char *)&((int *)(sObjWidths + sizeBits))[shape];
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 4 -- OAM::Render(bool, OamAttr *, int, int, int, int, int, int, int, int) */
/* Kept, measured 2026-11-16 (#821). Render is the only function in the
 * bracket, and it needs both settings: without either it is the right size
 * but 279 words off; propagation off alone 0x698, loop invariants off alone
 * 0x688. With neither, the closest spelling found (tile read as
 * attr->charNo, the sine table through FX_SinIdx/FX_CosIdx, identical
 * either way) is 0x690 with 220 words off, in three places: loop-invariant
 * motion hoists the matrix's `mtxIdx + 1` ahead of the loop, which shifts
 * every later stack slot by 4 and re-colours the rotation block's s64
 * products. Not moved: s64 assignment order and declaration order (5 + 2
 * orders, identical), mtxIdx before / after sinIdx (0x68c / identical),
 * s16 or u16 mtxIdx (0x694), `&FX_SinCosTable_[mtxIdx]` + [1] (0x684),
 * sin read before cos (218 off), Matrix2x2 scoped in the branch and
 * `for (;;)` (identical), `while (*pCount < 128)` (0x6a8). Propagation off
 * is not a TU-wide build flag: file-wide it breaks LoadAffineParams, the
 * 8-parameter Render and Reset (re-measured #821 r105 with loop invariants
 * off file-wide); optimization_level 2 file-wide breaks three functions,
 * level 3 leaves this one at 0x688. */
#pragma opt_propagation off
/* Kept (#821 r79): with loop invariants on, mtxIdx declared in the matrix block is 0x690 but 16
   words off (the sin/cos/mtx spill slots trade places with halfW/halfH); four declaration
   orders and scoped halfW/halfH stay there, all three indices scoped is 0x688, mtxIdx at the
   loop top or inline 0x698. */

void OAM::Render(bool sub, struct OamAttr *attr_, int xOff, int yOff, int palette, int priority,
                 int scaleX, int scaleY, int rotation, int mode) {
    /* The 10-parameter form: walks a chain of template entries (terminated by
     * a3 == 0xffff) and writes each into whichever OAM buffer is being filled
     * this frame, clipping against the screen; a non-unit scale or a rotation
     * goes through an affine slot from LoadAffineParams. palette / priority
     * == -1 keep the entry's own bits, mode > 0 overrides the entry's object
     * mode.
     *
     * The scalar parameters are used DIRECTLY, never copied into locals,
     * which is what reproduces the ROM's prologue register-homing order.
     * The 0x100 / 0x300 / 0 constants the prologue spills are the compiler's
     * own hoist of the bare literals below. Under the two pragmas the sine
     * table stays indexed by the hoisted sinIdx/cosIdx/mtxIdx and the tile
     * number stays a two-step shift: FX_SinIdx/FX_CosIdx in the matrix
     * measure 0x680, attr->charNo 4 words off. `attr_` is spelled OamAttr*
     * for the call-site declarations; the body views it as GXOamAttr. */
    GXOamAttr *attr = (GXOamAttr *)attr_;
    int priVal;
    int palVal;
    int *pCount;
    int *pAff;
    int sinIdx;
    int cosIdx;
    int mtxIdx;
    int halfW;
    int halfH;
    s64 tcy;
    s64 tsx;
    s64 tsy;
    s64 tcx;
    struct Matrix2x2 m;
    int y;
    int w;
    GXOamAttr *dst;
    int x;
    int om;

    if (!sub || gOamMainScreenOnly[0] == 1) {
        pCount = &objCountMain;
        dst = bufferMain + *pCount;
        pAff = &curAffineSetMain;
    } else {
        pCount = &objCountSub;
        dst = bufferSub + *pCount;
        pAff = &curAffineSetSub;
    }

    sinIdx = ((u16)(s16)rotation >> 4) * 2;
    mtxIdx = (rotation >> 4) * 2;
    cosIdx = sinIdx + 1;

    while (1) {
        if (*pCount >= OAM_NUM_ATTRS)
            return;

        {
            int t = attr->x;
            s8 u;
            if (t >= OAM_X_NEGATIVE)
                t -= OAM_X_RANGE;
            x = t;
            u = attr->y;
            w = GetObjWidth(attr->shape, attr->size);
            {
                int h;
                h = GetObjHeight(attr->shape, attr->size);
                y = u;

                if (scaleX != FX32_CONST(1.0) || scaleY != FX32_CONST(1.0) || rotation != 0) {
                    x = (x + (w >> 1)) << 12;
                    y = (y + (h >> 1)) << 12;
                    halfW = w >> 1;
                    halfH = h >> 1;
                    if (scaleX != FX32_CONST(1.0))
                        x = FX_Div(x, scaleX);
                    if (scaleY != FX32_CONST(1.0))
                        y = FX_Div(y, scaleY);
                    if (rotation != 0) {
                        s16 s, c;
                        s = FX_SinCosTable_[sinIdx];
                        c = FX_SinCosTable_[cosIdx];
                        tcy = (s64)c * y;
                        tcx = (s64)c * x;
                        tsy = (s64)s * y;
                        tsx = (s64)s * x;
                        x = (((int)((tcx + FX32_CONST(0.5)) >> 12) - (int)((tsy + FX32_CONST(0.5)) >> 12)) >> 12) -
                            halfW;
                        y = (((int)((tcy + FX32_CONST(0.5)) >> 12) + (int)((tsx + FX32_CONST(0.5)) >> 12)) >> 12) -
                            halfH;
                    } else {
                        x = (x >> 12) - halfW;
                        y = (y >> 12) - halfH;
                    }
                    if (attr->rsMode != 1) {
                        w <<= 1;
                        x -= halfW;
                        h <<= 1;
                        y -= halfH;
                    }
                }

                x += xOff;
                y += yOff;

                if (rotation != 0) {
                    if (w < h)
                        w = h;
                    if (x + w < 0 || x > OAM_SCREEN_WIDTH) {
                        if (attr->attr3 == OAM_ATTR3_LAST)
                            return;
                        attr++;
                        continue;
                    }
                    if (y + w < 0 || y > OAM_SCREEN_HEIGHT) {
                        if (attr->attr3 == OAM_ATTR3_LAST)
                            return;
                        attr++;
                        continue;
                    }
                } else {
                    if (x + w < 0 || x > OAM_SCREEN_WIDTH) {
                        if (attr->attr3 == OAM_ATTR3_LAST)
                            return;
                        attr++;
                        continue;
                    }
                    if (y + h < 0 || y > OAM_SCREEN_HEIGHT) {
                        if (attr->attr3 == OAM_ATTR3_LAST)
                            return;
                        attr++;
                        continue;
                    }
                }
            }
        }
        if (palette == -1)
            palVal = attr->cParam;
        else
            palVal = palette;
        if (priority == -1)
            priVal = attr->priority;
        else
            priVal = priority;
        if (mode > 0)
            om = mode;
        else
            om = attr->objMode;

        {
            int aff;
            u32 ipVal;
            if (scaleX != FX32_CONST(1.0) || scaleY != FX32_CONST(1.0) || rotation != 0) {
                s16 c2 = FX_SinCosTable_[mtxIdx + 1];
                m.m00 = (c2 * scaleX + FX32_CONST(0.5)) >> 12;
                {
                    s16 s2 = FX_SinCosTable_[mtxIdx];
                    m.m01 = (s2 * scaleX + FX32_CONST(0.5)) >> 12;
                    m.m10 = -((s2 * scaleY + FX32_CONST(0.5)) >> 12);
                }
                m.m11 = (c2 * scaleY + FX32_CONST(0.5)) >> 12;
                if (attr->attr01 & OAM_ATTR01_HFLIP) {
                    m.m00 = -m.m00;
                    m.m01 = -m.m01;
                }
                if (attr->attr01 & OAM_ATTR01_VFLIP) {
                    m.m10 = -m.m10;
                    m.m11 = -m.m11;
                }
                aff = LoadAffineParams((struct OamAttr *)(dst - *pCount), pAff, &m);
                if (aff == -1) {
                    if (attr->attr3 == OAM_ATTR3_LAST)
                        return;
                    attr++;
                    continue;
                }
                if (attr->rsMode == 1)
                    ipVal = OAM_ATTR01_AFFINE;
                else
                    ipVal = OAM_ATTR01_AFFINE_DOUBLE;
            } else {
                ipVal = attr->attr01 & OAM_ATTR01_FLIP_MASK;
                aff = 0;
            }
            {
                /* Kept (#821 r76): genuine; the ROM reads attr2 and attr3 as one word and GXOamAttr
                   has no word member for them. */
                u32 a23 = *(u32 *)&attr->attr2;
                u32 a01 = attr->attr01;
                u32 tile, mosaic, maskbits;
                int color;
                tile = a23 << 22;
                tile = tile >> 22;
                color = ((a01 << 18) >> 31);
                maskbits = a01 & OAM_ATTR01_SHAPE_SIZE_MASK;
                mosaic = (a01 << 19) >> 31;
                if (ipVal == OAM_ATTR01_AFFINE || ipVal == OAM_ATTR01_AFFINE_DOUBLE) {
                    if (om == OAM_MODE_BITMAP)
                        dst->attr01 =
                            ipVal |
                            ((maskbits | ((y & OAM_ATTR0_Y_MASK) | (aff << 25) | (om << 10) | (mosaic << 12))) |
                             ((x & OAM_ATTR1_X_MASK) << 16));
                    else
                        dst->attr01 =
                            ipVal | ((maskbits | ((y & OAM_ATTR0_Y_MASK) | ((aff << 25) | (color << 13)) |
                                                  (om << 10) | (mosaic << 12))) |
                                     ((x & OAM_ATTR1_X_MASK) << 16));
                } else if (om == OAM_MODE_BITMAP)
                    dst->attr01 = ipVal | ((maskbits | ((y & OAM_ATTR0_Y_MASK) | (om << 10) | (mosaic << 12))) |
                                           ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    dst->attr01 =
                        ipVal |
                        ((maskbits | ((y & OAM_ATTR0_Y_MASK) | (color << 13) | (om << 10) | (mosaic << 12))) |
                         ((x & OAM_ATTR1_X_MASK) << 16));
                dst->attr2 = (u16)((tile | (priVal << 10)) | (palVal << 12));
            }
        }
        dst++;
        *pCount = *pCount + 1;
        if (attr->attr3 == OAM_ATTR3_LAST)
            return;
        attr++;
    }
}
#pragma cplusplus on
#pragma opt_propagation on

/* -------------------------------------------------------------------------- */
/* One object, one scale, one rotation.
 * Scale and rotation are ints. */
OamAttr *OAM::Render(bool draw, OamAttr *obj_, int px, int py, int pal, int prio, int scale0,
                     int rot0) {
    GXOamAttr *obj = (GXOamAttr *)obj_;
    int *counter;
    int *affctr;
    int cnt;
    int h;
    int idx;
    int scale;
    int rot;
    int w;
    GXOamAttr *res;
    int x;
    int y;
    Matrix2x2 mtx;
    scale = scale0;
    rot = rot0;
    if ((!draw) || (gOamMainScreenOnly[0] == 1)) {
        counter = &objCountMain;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS) {
            return 0;
        }
        res = &bufferMain[cnt];
        affctr = &curAffineSetMain;
    } else {
        counter = &objCountSub;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS) {
            return 0;
        }
        res = &bufferSub[cnt];
        affctr = &curAffineSetSub;
    }
    x = obj->x;
    if (x >= OAM_X_NEGATIVE) {
        x -= OAM_X_RANGE;
    }
    y = (s8)obj->y;
    w = OAM::GetObjWidth(obj->shape, obj->size);
    h = OAM::GetObjHeight(obj->shape, obj->size);
    if (rot != 0) {
        int sy;
        int sx;
        int c;
        int s;
        s = FX_SinIdx((u16)(s16)rot >> 4);
        c = FX_CosIdx((u16)(s16)rot >> 4);
        sy = y + (h >> 1);
        sx = x + (w >> 1);
        x = (((sx * c) - (sy * s)) >> 12) - (w >> 1);
        y = (((sy * c) + (sx * s)) >> 12) - (h >> 1);
    }
    if ((scale != FX32_CONST(1.0)) || (rot != 0)) {
        if (obj->rsMode != 1) {
            x -= w >> 1;
            y -= h >> 1;
            w <<= 1;
            h <<= 1;
        }
    }
    x += px;
    y += py;
    if (rot != 0) {
        if (w < h) {
            w = h;
        }
        if (((x + w) < 0) || (x > OAM_SCREEN_WIDTH)) {
            return 0;
        }
        if (((y + w) < 0) || (y > OAM_SCREEN_HEIGHT)) {
            return 0;
        }
    } else {
        if (((x + w) < 0) || (x > OAM_SCREEN_WIDTH)) {
            return 0;
        }
        if (((y + h) < 0) || (y > OAM_SCREEN_HEIGHT)) {
            return 0;
        }
    }
    if (pal == (-1)) {
        pal = obj->cParam;
    }
    if (prio == (-1)) {
        prio = obj->priority;
    }
    {
        u32 flags;
        if ((scale != FX32_CONST(1.0)) || (rot != 0)) {
            int s = FX_SinIdx(rot >> 4);
            int c = FX_CosIdx(rot >> 4);
            int cs = ((c * scale) + FX32_CONST(0.5)) >> 12;
            int ss = ((s * scale) + FX32_CONST(0.5)) >> 12;
            mtx.m00 = cs;
            mtx.m10 = -ss;
            mtx.m11 = cs;
            mtx.m01 = ss;
            if (obj->attr01 & OAM_ATTR01_FLIP_H) {
                mtx.m01 = -ss;
                mtx.m00 = -cs;
            }
            if (obj->attr01 & OAM_ATTR01_FLIP_V) {
                mtx.m10 = -mtx.m10;
                mtx.m11 = -mtx.m11;
            }
            idx = OAM::LoadAffineParams((OamAttr *)(res - *counter), affctr, &mtx);
            if (idx == (-1)) {
                return 0;
            }
            if (obj->rsMode == 1) {
                flags = OAM_ATTR01_AFFINE;
            } else {
                flags = OAM_ATTR01_AFFINE_DOUBLE;
            }
        } else {
            idx = 0;
            flags = obj->attr01 & (OAM_ATTR01_FLIP_H | OAM_ATTR01_FLIP_V);
        }
        {
            u32 mode;
            u32 mosaic;
            u32 mask;
            u32 dep;
            u32 tiles;
            tiles = obj->charNo;
            {
                dep = obj->colorMode;
                mask = obj->attr01 & OAM_ATTR01_SHAPE_SIZE_MASK;
                mosaic = obj->mosaic;
                mode = obj->objMode;
            }
            if ((flags == OAM_ATTR01_AFFINE) || (flags == OAM_ATTR01_AFFINE_DOUBLE)) {
                if (mode == OAM_MODE_BITMAP) {
                    res->attr01 =
                        flags |
                        ((mask | ((((y & OAM_ATTR0_Y_MASK) | (idx << 25)) | (mode << 10)) | (mosaic << 12))) |
                         ((x & OAM_ATTR1_X_MASK) << 16));
                } else {
                    res->attr01 =
                        flags |
                        ((mask | ((((y & OAM_ATTR0_Y_MASK) | ((idx << 25) | (dep << 13))) | (mode << 10)) |
                                  (mosaic << 12))) |
                         ((x & OAM_ATTR1_X_MASK) << 16));
                }
            } else if (mode == OAM_MODE_BITMAP) {
                res->attr01 = flags | ((mask | (((y & OAM_ATTR0_Y_MASK) | (mode << 10)) | (mosaic << 12))) |
                                       ((x & OAM_ATTR1_X_MASK) << 16));
            } else {
                res->attr01 =
                    flags | ((mask | (((y & OAM_ATTR0_Y_MASK) | (dep << 13) | (mode << 10)) | (mosaic << 12))) |
                             ((x & OAM_ATTR1_X_MASK) << 16));
            }
            res->attr2 = (tiles | (prio << 10)) | (pal << 12);
        }
    }
    *counter += 1;
    return (OamAttr *)res;
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 6 -- OAM::Render(bool, OamAttr *, int, int, int, int, Matrix2x2 *) */
void OAM::Render(bool draw, OamAttr *obj_, int px, int py, int pal, int prio, Matrix2x2 *mtx) {
    /* Place one object into whichever OAM buffer is being written this frame,
     * clipping it against the screen first. `draw' is bool because the
     * mangled name says so (`Eb'); the ROM only ever tests it. */
    GXOamAttr *obj = (GXOamAttr *)obj_;
    GXOamAttr *res;
    int *counter;
    int *affctr;
    int cnt;
    int h;
    int idx;
    int w;
    int x;
    int y;

    if (!draw || gOamMainScreenOnly[0] == 1) {
        counter = &objCountMain;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS)
            return;
        res = &bufferMain[cnt];
        affctr = &curAffineSetMain;
    } else {
        counter = &objCountSub;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS)
            return;
        res = &bufferSub[cnt];
        affctr = &curAffineSetSub;
    }

    x = obj->x;
    if (x >= OAM_X_NEGATIVE)
        x -= OAM_X_RANGE;
    y = (s8)obj->y;
    x += px;
    y += py;
    w = GetObjWidth(obj->shape, obj->size);
    h = GetObjHeight(obj->shape, obj->size);

    if (mtx != 0) {
        if (obj->rsMode != 1) {
            x -= w >> 1;
            y -= h >> 1;
            w <<= 1;
            h <<= 1;
        }
    }

    if (x + w < 0)
        return;
    if (x > OAM_SCREEN_WIDTH)
        return;
    if (y + h < 0)
        return;
    if (y > OAM_SCREEN_HEIGHT)
        return;

    if (pal == -1)
        pal = obj->cParam;
    if (prio == -1)
        prio = obj->priority;

    {
        u32 flags;
        if (mtx != 0) {
            idx = LoadAffineParams((OamAttr *)(res - *counter), affctr, mtx);
            if (idx == -1)
                return;
            if (obj->rsMode == 1)
                flags = OAM_ATTR01_AFFINE;
            else
                flags = OAM_ATTR01_AFFINE_DOUBLE;
        } else {
            idx = 0;
            flags = obj->attr01 & (OAM_ATTR01_FLIP_H | OAM_ATTR01_FLIP_V);
        }

        {
            u32 mode, mosaic, mask, dep, tiles;
            tiles = obj->charNo;
            dep = obj->colorMode;
            mask = obj->attr01 & OAM_ATTR01_SHAPE_SIZE_MASK;
            mosaic = obj->mosaic;
            mode = obj->objMode;

            if (flags == OAM_ATTR0_ROTSCALE || flags == (OAM_ATTR0_ROTSCALE | OAM_ATTR0_DOUBLE)) {
                if (mode == OAM_MODE_BITMAP)
                    res->attr01 =
                        flags | (mask | ((y & OAM_ATTR0_Y_MASK) | (idx << 25) | (mode << 10) | (mosaic << 12)) |
                                 ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    res->attr01 = flags | (mask |
                                           ((y & OAM_ATTR0_Y_MASK) | ((idx << 25) | (dep << 13)) |
                                            (mode << 10) | (mosaic << 12)) |
                                           ((x & OAM_ATTR1_X_MASK) << 16));
            } else {
                if (mode == OAM_MODE_BITMAP)
                    res->attr01 = flags | (mask | ((y & OAM_ATTR0_Y_MASK) | (mode << 10) | (mosaic << 12)) |
                                           ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    res->attr01 =
                        flags | (mask | ((y & OAM_ATTR0_Y_MASK) | (dep << 13) | (mode << 10) | (mosaic << 12)) |
                                 ((x & OAM_ATTR1_X_MASK) << 16));
            }
            res->attr2 = tiles | (prio << 10) | (pal << 12);
        }
    }
    *counter += 1;
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 7 -- OAM::Reset() */
void OAM::Reset() {
    int i;
    if (gOamMainScreenOnly[0] != 0) {
        for (i = 0; i < OAM_NUM_ENTRIES; i++) {
            bufferMain[i].attr01 = OAM_ATTR01_OFFSCREEN;
            bufferMain[i].attr2 = 0;
        }
    } else {
        bufferMain[0].attr01 = OAM_ATTR01_OFFSCREEN;
        bufferMain[0].attr2 = 0;
        MI_CpuCopy32(bufferMain, &bufferMain[1], 0x18); // entry 0 over entries 1-3 (3 entries of 8 bytes)
        MI_CpuCopyFast(bufferMain, &bufferMain[4], 0x3e0); // then over entries 4-127 (0x3e0 bytes)
        MI_CpuCopyFast(bufferMain, bufferSub, OAM_BYTES);
        objCountSub = 0;
        curAffineSetSub = 0;
    }
    objCountMain = 0;
    curAffineSetMain = 0;
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 8 -- OAM::Flush() */
void OAM::Flush()
{
    /* Flush the two 0x400-byte staging buffers out of the data cache so the
     * DMA that follows reads what the CPU just wrote. 0x400 is 128 entries
     * of 8 bytes, the full hardware OAM. */
    DC_FlushRange(bufferMain, OAM_TABLE_SIZE);
    DC_FlushRange(bufferSub, OAM_TABLE_SIZE);
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 9 -- OAM::Load() */
void OAM::Load()
{
    /* Push the assembled OAM buffers to the hardware. The single-buffer case
     * (gOamMainScreenOnly set) sends one buffer to the main engine and stops;
     * otherwise the two buffers swap roles with the display select (POWCNT1
     * bit 15: which engine drives the top screen), so each engine gets the
     * buffer assembled for the screen it is currently on. */
    if (gOamMainScreenOnly[0]) {
        GX_LoadOAM(bufferMain, 0, OAM_BYTES);
        return;
    }
    if (GX_GetDispSelect() == GX_DISP_SELECT_MAIN_SUB) {
        GX_LoadOAM(bufferMain, 0, OAM_BYTES);
        GXS_LoadOAM(bufferSub, 0, OAM_BYTES);
    } else {
        GX_LoadOAM(bufferSub, 0, OAM_BYTES);
        GXS_LoadOAM(bufferMain, 0, OAM_BYTES);
    }
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 10 -- OAM::RenderSub(OamAttr *, int, int) */
void OAM::RenderSub(OamAttr *data, s32 x, s32 y)
{
    /* The short form of the sub-screen sprite call: unscaled, unrotated, with
     * the palette and priority already in the attribute words. 0x1000 is 1.0
     * in 20.12; -1 in palette/priority/mode means "leave the attribute word
     * alone". The type is `OamAttr`, NOT `OamAttri` -- the extra `i` in
     * `P7OamAttrii` belongs to the parameter list. */
    OAM::Render(1, data, x, y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 11 -- OAM::RenderSub(OamAttr *, int, int, int, int) */
void OAM::RenderSub(OamAttr *data, s32 x, s32 y, s32 palette, s32 priority)
{
    /* The long form: same as the three-argument overload but with palette and
     * priority given explicitly rather than left as -1. Everything else is
     * still the identity transform -- 0x1000 scale in both axes (1.0 in
     * 20.12), no rotation, mode -1. */
    OAM::Render(1, data, x, y, palette, priority, FX32_ONE, FX32_ONE, 0, -1);
}

/* -------------------------------------------------------------------------- */
/* ROM ordinal 12 -- OAM::EnableSubOAM(OamTmp *) */
u32 OAM::EnableSubOAM(OamTmp *tmp) {
    /* Despite the name it only writes zero -- the flag is "sub OAM
     * suppressed", so enabling is clearing it. tmp is the caller's stack
     * slot; this body does not read it. The u32 return is a fiction
     * the ROM does not honour: the function falls off its end without
     * setting r0. The `(long) 0` cast is preserved verbatim. */
    gOamMainScreenOnly[0] = (long)0;
}

/* The OAM state: the sub-OAM suppress flag, the fill/affine counters and the
   main/sub staging buffers the render path writes. One object so the
   configured labels inside the run keep their symbols.txt addresses. */
u8 gOamMainScreenOnly[0xb78];
