#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_animation.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_shared.h"
#include "engine/math/matrix_2d.h"

#define OAMANIM_SCREEN_BOTH  2
#define OAMANIM_SCREEN_SUB   1
#define OAMANIM_SUB_ROW_OFFSET 192
#define OAMANIM_ROUND        0x800
#define OAM_ATTR1_FLIP_H     0x10000000
#define OAM_ATTR1_FLIP_V     0x20000000

void oam_animation_draw(SpriteAnimation* anim, int x, int y)
{
    if (anim->affine == 0)
        return;
    if (anim->tile == 0)
        return;

    int scale_x = anim->scale_x;
    if (scale_x == FX32_CONST(1.0) && anim->scale_y == FX32_CONST(1.0) && (u16)anim->rotation == 0) {
        int mode = anim->screen;
        if (mode == OAMANIM_SCREEN_BOTH) {
            g_oam::render(
                    0,
                    (OamEntry*)anim->tile,
                    x,
                    y + OAMANIM_SUB_ROW_OFFSET,
                    anim->palette,
                    anim->priority,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
            g_oam::render_sub((OamEntry*)anim->tile, x, y, anim->palette, anim->priority);
            return;
        }
        if (mode == OAMANIM_SCREEN_SUB) {
            g_oam::render_sub((OamEntry*)anim->tile, x, y, anim->palette, anim->priority);
            return;
        }
        g_oam::render(
                0, (OamEntry*)anim->tile, x, y, anim->palette, anim->priority, FX32_ONE, FX32_ONE, 0, -1
        );
        return;
    }

    int idx = ((u16)anim->rotation) >> 4;
    int scale_y = anim->scale_y;
    short cosVal = FX_CosIdx(idx);
    short sinVal = FX_SinIdx(idx);

    Mat2x2 m;
    m.m00 = (cosVal * scale_x + OAMANIM_ROUND) >> 12;
    m.m01 = (sinVal * scale_x + OAMANIM_ROUND) >> 12;
    m.m10 = -((sinVal * scale_y + OAMANIM_ROUND) >> 12);
    m.m11 = (cosVal * scale_y + OAMANIM_ROUND) >> 12;

    if (((GXOamAttr*)anim->tile)->attr01 & OAM_ATTR1_FLIP_H) {
        m.m00 = -m.m00;
        m.m01 = -m.m01;
    }
    if (((GXOamAttr*)anim->tile)->attr01 & OAM_ATTR1_FLIP_V) {
        m.m10 = -m.m10;
        m.m11 = -m.m11;
    }

    int mode = anim->screen;
    if (mode == OAMANIM_SCREEN_BOTH) {
        g_oam::render(
                false, (OamEntry*)anim->tile, x, y + OAMANIM_SUB_ROW_OFFSET, anim->palette, anim->priority, &m
        );
        g_oam::render(true, (OamEntry*)anim->tile, x, y, anim->palette, anim->priority, &m);
        return;
    }
    if (mode == OAMANIM_SCREEN_SUB) {
        g_oam::render(true, (OamEntry*)anim->tile, x, y, anim->palette, anim->priority, &m);
        return;
    }
    g_oam::render(false, (OamEntry*)anim->tile, x, y, anim->palette, anim->priority, &m);
}
