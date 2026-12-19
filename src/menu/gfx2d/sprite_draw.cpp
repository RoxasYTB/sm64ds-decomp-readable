#include "menu/gfx2d/menu_sprite.h"
#include "game/game_common.h"
#include "nitro/gx/gx_3d_immediate_commands.h"

void Ov007Sprite::Draw() {
    Vector3_16 v;
    int shadowAlpha;
    v.x = v.y = v.z = 0;
    G3_PushMtx();
    LoadTransform();
    DrawQuad(color, (alpha >> 12) & POLYGON_ALPHA_MASK, polygonId, drawFlags, &v.x);
    if (drawFlags & SPRITE_DRAW_SHADOW) {
        shadowAlpha = (alpha >> 12) - shadowAlphaDrop;
        if (shadowAlpha < 0) {
            shadowAlpha = 0;
        }
        G3_Scale(shadowScaleX, shadowScaleY, FX32_ONE);
        DrawQuad(0, shadowAlpha & POLYGON_ALPHA_MASK, shadowPolygonId, 0, &shadowOffset.x);
    }
    G3_PopMtx(1);
}
