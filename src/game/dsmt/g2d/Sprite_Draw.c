#include "Ov007Sprite.h"
#include "common.h"
#include "nitro/gx/g3imm_cmd.h"

/* Draws the sprite, then, when drawFlags & SPRITE_DRAW_SHADOW, a second black pass scaled
 * by shadowScaleX/Y and shifted by shadowOffset, its alpha lowered by
 * shadowAlphaDrop (medium-confidence "shadow", as Ov007Sprite.h says). */
void Sprite_Draw(Ov007Sprite *sprite) {
    Vector3_16 v;
    int shadowAlpha;
    v.x = v.y = v.z = 0;
    G3_PushMtx();
    Sprite_LoadTransform(sprite);
    Sprite_DrawQuad(sprite, sprite->color, (sprite->alpha >> 12) & POLYGON_ALPHA_MASK, sprite->polygonId, sprite->drawFlags, &v.x);
    if (sprite->drawFlags & SPRITE_DRAW_SHADOW) {
        shadowAlpha = (sprite->alpha >> 12) - sprite->shadowAlphaDrop;
        if (shadowAlpha < 0) {
            shadowAlpha = 0;
        }
        G3_Scale(sprite->shadowScaleX, sprite->shadowScaleY, FX32_ONE);
        Sprite_DrawQuad(sprite, 0, shadowAlpha & POLYGON_ALPHA_MASK, sprite->shadowPolygonId, 0, &sprite->shadowOffset.x);
    }
    G3_PopMtx(1);
}
