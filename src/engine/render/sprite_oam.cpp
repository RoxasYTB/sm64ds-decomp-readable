#pragma defer_codegen off

#pragma opt_loop_invariants off

#include "base_types.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_shared.h"
#include "nitro/gx/gx_display.h"
#include "engine/render/sprite_animation.h"
#include "nitro/os/os_cache_ops.h"

#include "engine/math/matrix_2d.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/gx/gx_vram_load.h"

#define OAM_ENTRIES_PER_AFFINE 4

#define OAM_NUM_ENTRIES 128
#define OAM_BYTES       0x400
#define OAM_ATTR01_FLIP_H 0x10000000
#define OAM_ATTR01_FLIP_V 0x20000000
#define OAM_ATTR0_ROTSCALE 0x100
#define OAM_ATTR0_DOUBLE   0x200

#define OAM_NUM_ATTRS     128
#define OAM_SCREEN_WIDTH  0x100
#define OAM_SCREEN_HEIGHT 0xc0
#define OAM_ATTR01_AFFINE          0x100
#define OAM_ATTR01_AFFINE_DOUBLE   0x300
#define OAM_ATTR01_HFLIP           0x10000000
#define OAM_ATTR01_VFLIP           0x20000000
#define OAM_ATTR01_FLIP_MASK       0x30000000
#define OAM_ATTR01_SHAPE_SIZE_MASK 0xc000c000
#define OAM_ATTR01_OFFSCREEN       0xc0
#define OAM_ATTR0_Y_MASK           0xff
#define OAM_ATTR1_X_MASK           0x1ff
#define OAM_X_NEGATIVE             0x100
#define OAM_X_RANGE                0x200
#define OAM_MODE_BITMAP            3
#define OAM_TABLE_SIZE             0x400

extern u8 gOamMainScreenOnly[];
extern const unsigned char sObjWidths[12] = {
    8, 16, 32, 64, 16, 32, 32, 64, 8, 8, 16, 32,
};
extern const unsigned char sObjHeights[12] = {
    8, 16, 32, 64, 8, 8, 16, 32, 16, 32, 32, 64,
};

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

static inline void SetAffineParams(OamAttr *oam, const Matrix2x2 *mtx) {
    oam[0].attr3 = mtx->m00 >> 4;
    oam[1].attr3 = mtx->m01 >> 4;
    oam[2].attr3 = mtx->m10 >> 4;
    oam[3].attr3 = mtx->m11 >> 4;
}

int OAM::LoadAffineParams(OamAttr *oam, int *count, Matrix2x2 *mtx)
{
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

u8 OAM::GetObjHeight(int shape, int sizeBits)
{
    return *(unsigned char *)&((int *)(sObjHeights + sizeBits))[shape];
}

u8 OAM::GetObjWidth(int shape, int sizeBits)
{
    return *(unsigned char *)&((int *)(sObjWidths + sizeBits))[shape];
}

#pragma opt_propagation off

void OAM::Render(bool sub, struct OamAttr *attr_, int xOff, int yOff, int palette, int priority,
                 int scaleX, int scaleY, int rotation, int mode) {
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

void OAM::Render(bool draw, OamAttr *obj_, int px, int py, int pal, int prio, Matrix2x2 *mtx) {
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
        MI_CpuCopy32(bufferMain, &bufferMain[1], 0x18);
        MI_CpuCopyFast(bufferMain, &bufferMain[4], 0x3e0);
        MI_CpuCopyFast(bufferMain, bufferSub, OAM_BYTES);
        objCountSub = 0;
        curAffineSetSub = 0;
    }
    objCountMain = 0;
    curAffineSetMain = 0;
}

void OAM::Flush()
{
    DC_FlushRange(bufferMain, OAM_TABLE_SIZE);
    DC_FlushRange(bufferSub, OAM_TABLE_SIZE);
}

void OAM::Load()
{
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

void OAM::RenderSub(OamAttr *data, s32 x, s32 y)
{
    OAM::Render(1, data, x, y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

void OAM::RenderSub(OamAttr *data, s32 x, s32 y, s32 palette, s32 priority)
{
    OAM::Render(1, data, x, y, palette, priority, FX32_ONE, FX32_ONE, 0, -1);
}

u32 OAM::EnableSubOAM(OamTmp *tmp) {
    gOamMainScreenOnly[0] = (long)0;
}

u8 gOamMainScreenOnly[0xb78];
