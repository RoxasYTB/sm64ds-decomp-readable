#include "types.h"
#include "decl_common.h"
#include "Ov007Sprite.h"

/* Allocates a 0x88-byte sprite with room for `count` texture frames (all
 * null) and the defaults: unit scale, white, opaque, polygon id 0x23, shadow
 * pass id 0x24 at 25 less alpha. */
Ov007Sprite *Sprite_Create(int count) {
    Ov007Sprite *sprite = MenuMem_Alloc(0, sizeof(Ov007Sprite));
    int i;

    sprite->frame = 0;
    sprite->frameCount = count;
    sprite->frames = MenuMem_Alloc(0, count << 2);
    for (i = 0; i < count; i++) {
        sprite->frames[i] = 0;
    }

    sprite->drawFlags = 0;
    sprite->repeatV = 1;
    sprite->repeatU = sprite->repeatV;
    sprite->screenY = 0;
    sprite->screenX = sprite->screenY;
    sprite->height = 0;
    sprite->width = sprite->height;

    {
        VecFx32 z3 = {0, 0, 0};
        sprite->pos = z3;

        sprite->worldHeight = 0;
        sprite->worldWidth = sprite->worldHeight;
        sprite->scaleY = FX32_CONST(1.0);
        sprite->scaleX = sprite->scaleY;
        sprite->rotZ = 0;
        sprite->rotY = sprite->rotZ;
        sprite->rotX = sprite->rotY;

        {
            VecFx32 z3b = {0, 0, 0};
            sprite->posOffset = z3b;
        }
    }

    sprite->cornerColors[3] = GX_RGB(31, 31, 31);
    sprite->cornerColors[2] = sprite->cornerColors[3];
    sprite->cornerColors[1] = sprite->cornerColors[2];
    sprite->cornerColors[0] = sprite->cornerColors[1];
    sprite->color = GX_RGB(31, 31, 31);
    sprite->polygonId = SPRITE_DEFAULT_POLYGON_ID;
    sprite->alpha = FX32_CONST(31);
    sprite->texRepeat = SPRITE_TEX_REPEAT_BOTH;
    sprite->texFlip = 0;
    sprite->texColor0 = 0;
    sprite->texT = 0;
    sprite->texS = sprite->texT;
    sprite->polygonAttr = 0;
    sprite->shadowScaleY = FX32_CONST(1.0);
    sprite->shadowScaleX = sprite->shadowScaleY;
    sprite->shadowAlphaDrop = SPRITE_SHADOW_ALPHA_DROP;
    sprite->shadowPolygonId = SPRITE_SHADOW_POLYGON_ID;

    {
        VecFx16 zero = {0, 0, 0};
        sprite->shadowOffset = zero;
    }
    sprite->tilemap = 0;
    return sprite;
}
