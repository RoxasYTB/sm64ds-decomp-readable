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

extern u8 g_oam_main_screen_only[];
extern const unsigned char s_obj_widths[12] = {
    8, 16, 32, 64, 16, 32, 32, 64, 8, 8, 16, 32,
};
extern const unsigned char s_obj_heights[12] = {
    8, 16, 32, 64, 8, 8, 16, 32, 16, 32, 32, 64,
};

void SpriteAnimation::init(int* src, int screen, int loops, u8 enabled, u8 affine)
{
    this->frames = (const SpriteAnimFrame*)src[0];
    this->frameCount = src[1];
    oam_animation_restart(this);
    this->palette = -1;
    this->priority = -1;
    this->scale_x = FX32_CONST(1.0);
    this->scale_y = FX32_CONST(1.0);
    this->rotation = 0;
    this->loops = loops;
    this->enabled = enabled;
    this->affine = affine;
    this->screen = screen;
}

static inline void set_affine_params(OamEntry* oam, const Mat2x2* matrix)
{
    oam[0].attr3 = matrix->m00 >> 4;
    oam[1].attr3 = matrix->m01 >> 4;
    oam[2].attr3 = matrix->m10 >> 4;
    oam[3].attr3 = matrix->m11 >> 4;
}

int g_oam::load_affine_params(OamEntry* oam, int* count, Mat2x2* matrix)
{
    u16 pa = matrix->m00 >> 4;
    u16 pb = matrix->m01 >> 4;
    u16 pc = matrix->m10 >> 4;
    u16 pd = matrix->m11 >> 4;
    int i;

    for (i = 0; i < *count; i += OAM_ENTRIES_PER_AFFINE) {
        if (pa == (oam + i)[0].attr3 && pb == (oam + i)[1].attr3 && pc == (oam + i)[2].attr3
            && pd == (oam + i)[3].attr3)
            return i >> 2;
    }
    if (*count >= OAM_NUM_ATTRS)
        return -1;
    set_affine_params(&oam[*count], matrix);

    int slot = *count >> 2;
    *count += OAM_ENTRIES_PER_AFFINE;
    return slot;
}

u8 g_oam::get_obj_height(int shape, int size_bits)
{
    return *(unsigned char*)&((int*)(s_obj_heights + size_bits))[shape];
}

u8 g_oam::get_obj_width(int shape, int size_bits)
{
    return *(unsigned char*)&((int*)(s_obj_widths + size_bits))[shape];
}

#pragma opt_propagation off

void g_oam::render(
        bool sub,
        struct OamEntry* attr_,
        int x_off,
        int y_off,
        int palette,
        int priority,
        int scale_x,
        int scale_y,
        int rotation,
        int mode
)
{
    GXOamAttr* attr = (GXOamAttr*)attr_;
    int pri_val;
    int pal_val;
    int* p_count;
    int* p_aff;
    int sin_idx;
    int cos_idx;
    int mtx_idx;
    int half_w;
    int half_h;
    s64 tcy;
    s64 tsx;
    s64 tsy;
    s64 tcx;
    struct Mat2x2 m;
    int y;
    int w;
    GXOamAttr* dst;
    int x;
    int om;

    if (!sub || g_oam_main_screen_only[0] == 1) {
        p_count = &obj_count_main;
        dst = buffer_main + *p_count;
        p_aff = &cur_affine_set_main;
    } else {
        p_count = &obj_count_sub;
        dst = buffer_sub + *p_count;
        p_aff = &cur_affine_set_sub;
    }

    sin_idx = ((u16)(s16)rotation >> 4) * 2;
    mtx_idx = (rotation >> 4) * 2;
    cos_idx = sin_idx + 1;

    while (1) {
        if (*p_count >= OAM_NUM_ATTRS)
            return;

        {
            int t = attr->x;
            s8 u;
            if (t >= OAM_X_NEGATIVE)
                t -= OAM_X_RANGE;
            x = t;
            u = attr->y;
            w = get_obj_width(attr->shape, attr->size);
            {
                int h;
                h = get_obj_height(attr->shape, attr->size);
                y = u;

                if (scale_x != FX32_CONST(1.0) || scale_y != FX32_CONST(1.0) || rotation != 0) {
                    x = (x + (w >> 1)) << 12;
                    y = (y + (h >> 1)) << 12;
                    half_w = w >> 1;
                    half_h = h >> 1;
                    if (scale_x != FX32_CONST(1.0))
                        x = FX_Div(x, scale_x);
                    if (scale_y != FX32_CONST(1.0))
                        y = FX_Div(y, scale_y);
                    if (rotation != 0) {
                        s16 sin_v, cos_v;
                        sin_v = FX_SinCosTable_[sin_idx];
                        cos_v = FX_SinCosTable_[cos_idx];
                        tcy = (s64)cos_v * y;
                        tcx = (s64)cos_v * x;
                        tsy = (s64)sin_v * y;
                        tsx = (s64)sin_v * x;
                        x = (((int)((tcx + FX32_CONST(0.5)) >> 12) - (int)((tsy + FX32_CONST(0.5)) >> 12))
                             >> 12)
                                - half_w;
                        y = (((int)((tcy + FX32_CONST(0.5)) >> 12) + (int)((tsx + FX32_CONST(0.5)) >> 12))
                             >> 12)
                                - half_h;
                    } else {
                        x = (x >> 12) - half_w;
                        y = (y >> 12) - half_h;
                    }
                    if (attr->rsMode != 1) {
                        w <<= 1;
                        x -= half_w;
                        h <<= 1;
                        y -= half_h;
                    }
                }

                x += x_off;
                y += y_off;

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
            pal_val = attr->c_param;
        else
            pal_val = palette;
        if (priority == -1)
            pri_val = attr->priority;
        else
            pri_val = priority;
        if (mode > 0)
            om = mode;
        else
            om = attr->objMode;

        {
            int aff;
            u32 ip_val;
            if (scale_x != FX32_CONST(1.0) || scale_y != FX32_CONST(1.0) || rotation != 0) {
                s16 c2 = FX_SinCosTable_[mtx_idx + 1];
                m.m00 = (c2 * scale_x + FX32_CONST(0.5)) >> 12;
                {
                    s16 s2 = FX_SinCosTable_[mtx_idx];
                    m.m01 = (s2 * scale_x + FX32_CONST(0.5)) >> 12;
                    m.m10 = -((s2 * scale_y + FX32_CONST(0.5)) >> 12);
                }
                m.m11 = (c2 * scale_y + FX32_CONST(0.5)) >> 12;
                if (attr->attr01 & OAM_ATTR01_HFLIP) {
                    m.m00 = -m.m00;
                    m.m01 = -m.m01;
                }
                if (attr->attr01 & OAM_ATTR01_VFLIP) {
                    m.m10 = -m.m10;
                    m.m11 = -m.m11;
                }
                aff = load_affine_params((struct OamEntry*)(dst - *p_count), p_aff, &m);
                if (aff == -1) {
                    if (attr->attr3 == OAM_ATTR3_LAST)
                        return;
                    attr++;
                    continue;
                }
                if (attr->rsMode == 1)
                    ip_val = OAM_ATTR01_AFFINE;
                else
                    ip_val = OAM_ATTR01_AFFINE_DOUBLE;
            } else {
                ip_val = attr->attr01 & OAM_ATTR01_FLIP_MASK;
                aff = 0;
            }
            {
                u32 a23 = *(u32*)&attr->attr2;
                u32 a01 = attr->attr01;
                u32 tile, mosaic, maskbits;
                s32 color;
                tile = a23 << 22;
                tile = tile >> 22;
                color = ((a01 << 18) >> 31);
                maskbits = a01 & OAM_ATTR01_SHAPE_SIZE_MASK;
                mosaic = (a01 << 19) >> 31;
                if (ip_val == OAM_ATTR01_AFFINE || ip_val == OAM_ATTR01_AFFINE_DOUBLE) {
                    if (om == OAM_MODE_BITMAP)
                        dst->attr01 = ip_val
                                | ((maskbits
                                    | ((y & OAM_ATTR0_Y_MASK) | (aff << 25) | (om << 10) | (mosaic << 12)))
                                   | ((x & OAM_ATTR1_X_MASK) << 16));
                    else
                        dst->attr01 = ip_val
                                | ((maskbits
                                    | ((y & OAM_ATTR0_Y_MASK) | ((aff << 25) | (color << 13)) | (om << 10)
                                       | (mosaic << 12)))
                                   | ((x & OAM_ATTR1_X_MASK) << 16));
                } else if (om == OAM_MODE_BITMAP)
                    dst->attr01 = ip_val
                            | ((maskbits | ((y & OAM_ATTR0_Y_MASK) | (om << 10) | (mosaic << 12)))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    dst->attr01 = ip_val
                            | ((maskbits
                                | ((y & OAM_ATTR0_Y_MASK) | (color << 13) | (om << 10) | (mosaic << 12)))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                dst->attr2 = (u16)((tile | (pri_val << 10)) | (pal_val << 12));
            }
        }
        dst++;
        *p_count = *p_count + 1;
        if (attr->attr3 == OAM_ATTR3_LAST)
            return;
        attr++;
    }
}
#pragma cplusplus on
#pragma opt_propagation on

OamEntry* g_oam::render(
        bool draw,
        OamEntry* obj_,
        int pos_x,
        int pos_y,
        int pal,
        int prio,
        int requested_scale,
        int requested_angle
)
{
    GXOamAttr* obj = (GXOamAttr*)obj_;
    int* counter;
    int* affctr;
    int cnt;
    int span_h;
    int idx;
    int scale;
    int rot_angle;
    int span_w;
    GXOamAttr* res;
    int x;
    int y;
    Mat2x2 matrix;
    scale = requested_scale;
    rot_angle = requested_angle;
    if ((!draw) || (g_oam_main_screen_only[0] == 1)) {
        counter = &obj_count_main;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS) {
            return 0;
        }
        res = &buffer_main[cnt];
        affctr = &cur_affine_set_main;
    } else {
        counter = &obj_count_sub;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS) {
            return 0;
        }
        res = &buffer_sub[cnt];
        affctr = &cur_affine_set_sub;
    }
    x = obj->x;
    if (x >= OAM_X_NEGATIVE) {
        x -= OAM_X_RANGE;
    }
    y = (s8)obj->y;
    span_w = g_oam::get_obj_width(obj->shape, obj->size);
    span_h = g_oam::get_obj_height(obj->shape, obj->size);
    if (rot_angle != 0) {
        int centre_y;
        int centre_x;
        int cos_v;
        int sin_v;
        sin_v = FX_SinIdx((u16)(s16)rot_angle >> 4);
        cos_v = FX_CosIdx((u16)(s16)rot_angle >> 4);
        centre_y = y + (span_h >> 1);
        centre_x = x + (span_w >> 1);
        x = (((centre_x * cos_v) - (centre_y * sin_v)) >> 12) - (span_w >> 1);
        y = (((centre_y * cos_v) + (centre_x * sin_v)) >> 12) - (span_h >> 1);
    }
    if ((scale != FX32_CONST(1.0)) || (rot_angle != 0)) {
        if (obj->rsMode != 1) {
            x -= span_w >> 1;
            y -= span_h >> 1;
            span_w <<= 1;
            span_h <<= 1;
        }
    }
    x += pos_x;
    y += pos_y;
    if (rot_angle != 0) {
        if (span_w < span_h) {
            span_w = span_h;
        }
        if (((x + span_w) < 0) || (x > OAM_SCREEN_WIDTH)) {
            return 0;
        }
        if (((y + span_w) < 0) || (y > OAM_SCREEN_HEIGHT)) {
            return 0;
        }
    } else {
        if (((x + span_w) < 0) || (x > OAM_SCREEN_WIDTH)) {
            return 0;
        }
        if (((y + span_h) < 0) || (y > OAM_SCREEN_HEIGHT)) {
            return 0;
        }
    }
    if (pal == (-1)) {
        pal = obj->c_param;
    }
    if (prio == (-1)) {
        prio = obj->priority;
    }
    {
        u32 flags;
        if ((scale != FX32_CONST(1.0)) || (rot_angle != 0)) {
            int sin_v = FX_SinIdx(rot_angle >> 4);
            int cos_v = FX_CosIdx(rot_angle >> 4);
            int cs = ((cos_v * scale) + FX32_CONST(0.5)) >> 12;
            int ss = ((sin_v * scale) + FX32_CONST(0.5)) >> 12;
            matrix.m00 = cs;
            matrix.m10 = -ss;
            matrix.m11 = cs;
            matrix.m01 = ss;
            if (obj->attr01 & OAM_ATTR01_FLIP_H) {
                matrix.m01 = -ss;
                matrix.m00 = -cs;
            }
            if (obj->attr01 & OAM_ATTR01_FLIP_V) {
                matrix.m10 = -matrix.m10;
                matrix.m11 = -matrix.m11;
            }
            idx = g_oam::load_affine_params((OamEntry*)(res - *counter), affctr, &matrix);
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
            tiles = obj->char_no;
            {
                dep = obj->color_mode;
                mask = obj->attr01 & OAM_ATTR01_SHAPE_SIZE_MASK;
                mosaic = obj->mosaic;
                mode = obj->objMode;
            }
            if ((flags == OAM_ATTR01_AFFINE) || (flags == OAM_ATTR01_AFFINE_DOUBLE)) {
                if (mode == OAM_MODE_BITMAP) {
                    res->attr01 = flags
                            | ((mask
                                | ((((y & OAM_ATTR0_Y_MASK) | (idx << 25)) | (mode << 10)) | (mosaic << 12)))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                } else {
                    res->attr01 = flags
                            | ((mask
                                | ((((y & OAM_ATTR0_Y_MASK) | ((idx << 25) | (dep << 13))) | (mode << 10))
                                   | (mosaic << 12)))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                }
            } else if (mode == OAM_MODE_BITMAP) {
                res->attr01 = flags
                        | ((mask | (((y & OAM_ATTR0_Y_MASK) | (mode << 10)) | (mosaic << 12)))
                           | ((x & OAM_ATTR1_X_MASK) << 16));
            } else {
                res->attr01 = flags
                        | ((mask | (((y & OAM_ATTR0_Y_MASK) | (dep << 13) | (mode << 10)) | (mosaic << 12)))
                           | ((x & OAM_ATTR1_X_MASK) << 16));
            }
            res->attr2 = (tiles | (prio << 10)) | (pal << 12);
        }
    }
    *counter += 1;
    return (OamEntry*)res;
}

void g_oam::render(bool draw, OamEntry* obj_, int pos_x, int pos_y, int pal, int prio, Mat2x2* matrix)
{
    GXOamAttr* obj = (GXOamAttr*)obj_;
    GXOamAttr* res;
    int* counter;
    int* affctr;
    int cnt;
    int span_h;
    int idx;
    int span_w;
    int x;
    int y;

    if (!draw || g_oam_main_screen_only[0] == 1) {
        counter = &obj_count_main;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS)
            return;
        res = &buffer_main[cnt];
        affctr = &cur_affine_set_main;
    } else {
        counter = &obj_count_sub;
        cnt = *counter;
        if (cnt >= OAM_NUM_ATTRS)
            return;
        res = &buffer_sub[cnt];
        affctr = &cur_affine_set_sub;
    }

    x = obj->x;
    if (x >= OAM_X_NEGATIVE)
        x -= OAM_X_RANGE;
    y = (s8)obj->y;
    x += pos_x;
    y += pos_y;
    span_w = get_obj_width(obj->shape, obj->size);
    span_h = get_obj_height(obj->shape, obj->size);

    if (matrix != 0) {
        if (obj->rsMode != 1) {
            x -= span_w >> 1;
            y -= span_h >> 1;
            span_w <<= 1;
            span_h <<= 1;
        }
    }

    if (x + span_w < 0)
        return;
    if (x > OAM_SCREEN_WIDTH)
        return;
    if (y + span_h < 0)
        return;
    if (y > OAM_SCREEN_HEIGHT)
        return;

    if (pal == -1)
        pal = obj->c_param;
    if (prio == -1)
        prio = obj->priority;

    {
        u32 flags;
        if (matrix != 0) {
            idx = load_affine_params((OamEntry*)(res - *counter), affctr, matrix);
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
            tiles = obj->char_no;
            dep = obj->color_mode;
            mask = obj->attr01 & OAM_ATTR01_SHAPE_SIZE_MASK;
            mosaic = obj->mosaic;
            mode = obj->objMode;

            if (flags == OAM_ATTR0_ROTSCALE || flags == (OAM_ATTR0_ROTSCALE | OAM_ATTR0_DOUBLE)) {
                if (mode == OAM_MODE_BITMAP)
                    res->attr01 = flags
                            | (mask | ((y & OAM_ATTR0_Y_MASK) | (idx << 25) | (mode << 10) | (mosaic << 12))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    res->attr01 = flags
                            | (mask
                               | ((y & OAM_ATTR0_Y_MASK) | ((idx << 25) | (dep << 13)) | (mode << 10)
                                  | (mosaic << 12))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
            } else {
                if (mode == OAM_MODE_BITMAP)
                    res->attr01 = flags
                            | (mask | ((y & OAM_ATTR0_Y_MASK) | (mode << 10) | (mosaic << 12))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
                else
                    res->attr01 = flags
                            | (mask | ((y & OAM_ATTR0_Y_MASK) | (dep << 13) | (mode << 10) | (mosaic << 12))
                               | ((x & OAM_ATTR1_X_MASK) << 16));
            }
            res->attr2 = tiles | (prio << 10) | (pal << 12);
        }
    }
    *counter += 1;
}

void g_oam::reset()
{
    int i;
    if (g_oam_main_screen_only[0] != 0) {
        for (i = 0; i < OAM_NUM_ENTRIES; i++) {
            buffer_main[i].attr01 = OAM_ATTR01_OFFSCREEN;
            buffer_main[i].attr2 = 0;
        }
    } else {
        buffer_main[0].attr01 = OAM_ATTR01_OFFSCREEN;
        buffer_main[0].attr2 = 0;
        MI_CpuCopy32(buffer_main, &buffer_main[1], 0x18);
        MI_CpuCopyFast(buffer_main, &buffer_main[4], 0x3e0);
        MI_CpuCopyFast(buffer_main, buffer_sub, OAM_BYTES);
        obj_count_sub = 0;
        cur_affine_set_sub = 0;
    }
    obj_count_main = 0;
    cur_affine_set_main = 0;
}

void g_oam::Flush()
{
    DC_FlushRange(buffer_main, OAM_TABLE_SIZE);
    DC_FlushRange(buffer_sub, OAM_TABLE_SIZE);
}

void g_oam::load()
{
    if (g_oam_main_screen_only[0]) {
        GX_LoadOAM(buffer_main, 0, OAM_BYTES);
        return;
    }
    if (GX_GetDispSelect() == GX_DISP_SELECT_MAIN_SUB) {
        GX_LoadOAM(buffer_main, 0, OAM_BYTES);
        GXS_LoadOAM(buffer_sub, 0, OAM_BYTES);
    } else {
        GX_LoadOAM(buffer_sub, 0, OAM_BYTES);
        GXS_LoadOAM(buffer_main, 0, OAM_BYTES);
    }
}

void g_oam::render_sub(OamEntry* data, s32 x, s32 y)
{
    g_oam::render(1, data, x, y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

void g_oam::render_sub(OamEntry* data, s32 x, s32 y, s32 palette, s32 priority)
{
    g_oam::render(1, data, x, y, palette, priority, FX32_ONE, FX32_ONE, 0, -1);
}

u32 g_oam::enable_sub_oam(OamUnusedArg* unused_arg)
{
    g_oam_main_screen_only[0] = (long)0;
}

u8 g_oam_main_screen_only[0xb78];
