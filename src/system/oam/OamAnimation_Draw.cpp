//cpp
#include "OAM.h"
#include "OamAnimation.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gxcommon.h"
#include "Matrix2x2.h"

#define OAMANIM_SCREEN_BOTH  2 /* OamAnimation::screen: both engines, the main copy 192 rows lower */
#define OAMANIM_SCREEN_SUB   1 /* the sub engine only; 0 is the main engine */
#define OAMANIM_SUB_ROW_OFFSET 192 /* the height of a DS screen: the sub copy lies below the main */
#define OAMANIM_ROUND        0x800 /* half of 1 << 12, rounds the matrix products */
#define OAM_ATTR1_FLIP_H     0x10000000 /* attr1 bit 12 in the attr0 | attr1 << 16 word */
#define OAM_ATTR1_FLIP_V     0x20000000 /* attr1 bit 13 */

/* Draw an OamAnimation's current frame at (x, y). OamAnimation.h's names
 * are kept although this reader contradicts two of them: `tile` holds the
 * current frame's OamAttr list (OamAnimation_SetFrame copies it from the frame
 * table), and `affine` gates drawing at all. `screen` picks the engine
 * (0 main, 1 sub, 2 both, the main copy 0xc0 lower). */
void OamAnimation_Draw(OamAnimation *anim, int x, int y) {
    if (anim->affine == 0)
        return;
    if (anim->tile == 0)
        return;

    int scaleX = anim->scaleX;
    if (scaleX == FX32_CONST(1.0) && anim->scaleY == FX32_CONST(1.0) && (u16)anim->rotation == 0) {
        int mode = anim->screen;
        if (mode == OAMANIM_SCREEN_BOTH) {
            OAM::Render(0, (OamAttr *)anim->tile, x, y + OAMANIM_SUB_ROW_OFFSET, anim->palette, anim->priority, FX32_ONE,
                        FX32_ONE, 0, -1);
            OAM::RenderSub((OamAttr *)anim->tile, x, y, anim->palette, anim->priority);
            return;
        }
        if (mode == OAMANIM_SCREEN_SUB) {
            OAM::RenderSub((OamAttr *)anim->tile, x, y, anim->palette, anim->priority);
            return;
        }
        OAM::Render(0, (OamAttr *)anim->tile, x, y, anim->palette, anim->priority, FX32_ONE, FX32_ONE,
                    0, -1);
        return;
    }

    int idx = ((u16)anim->rotation) >> 4;
    int scaleY = anim->scaleY;
    short cosVal = FX_CosIdx(idx);
    short sinVal = FX_SinIdx(idx);

    Matrix2x2 m;
    m.m00 = (cosVal * scaleX + OAMANIM_ROUND) >> 12;
    m.m01 = (sinVal * scaleX + OAMANIM_ROUND) >> 12;
    m.m10 = -((sinVal * scaleY + OAMANIM_ROUND) >> 12);
    m.m11 = (cosVal * scaleY + OAMANIM_ROUND) >> 12;

    /* The first OamAttr's first word is attr0 | attr1 << 16: bits 28 and 29
       are attr1's horizontal and vertical flip. They are folded into the
       matrix here, because in an affine sprite those bits pick the matrix. */
    if (((GXOamAttr *)anim->tile)->attr01 & OAM_ATTR1_FLIP_H) {
        m.m00 = -m.m00;
        m.m01 = -m.m01;
    }
    if (((GXOamAttr *)anim->tile)->attr01 & OAM_ATTR1_FLIP_V) {
        m.m10 = -m.m10;
        m.m11 = -m.m11;
    }

    int mode = anim->screen;
    if (mode == OAMANIM_SCREEN_BOTH) {
        OAM::Render(false, (OamAttr *)anim->tile, x, y + OAMANIM_SUB_ROW_OFFSET, anim->palette, anim->priority, &m);
        OAM::Render(true, (OamAttr *)anim->tile, x, y, anim->palette, anim->priority, &m);
        return;
    }
    if (mode == OAMANIM_SCREEN_SUB) {
        OAM::Render(true, (OamAttr *)anim->tile, x, y, anim->palette, anim->priority, &m);
        return;
    }
    OAM::Render(false, (OamAttr *)anim->tile, x, y, anim->palette, anim->priority, &m);
}
