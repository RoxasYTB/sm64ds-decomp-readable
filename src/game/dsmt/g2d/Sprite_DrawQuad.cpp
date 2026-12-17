//cpp
#include "types.h"
#include "Ov007Sprite.h"
#include "Ov007Texture.h"
#include "nitro/fx/fx.h"
extern "C" void Texture_BindPalette(Ov007Texture *texture);
extern "C" void Sprite_EmitCells(int width, int height, fx32 texS, fx32 texT, int repeatU,
                                    int repeatV, u16 *tilemap, int texWidth);
extern "C" int gSpriteQuadScale;
#include "nitro/gx/g3imm_cmd.h"

/* The NitroSDK immediate-mode commands evaluate their arguments right to
 * left, which is the load order the ROM shows for the texcoord and translate
 * operands. */

/* Draws the sprite's textured quad in `color` at `alpha` (0-31) with
 * polygon id `polygonId`, moved by `offset`; `flags` is the sprite's
 * drawFlags for the plain pass (Sprite_Draw passes 0 for its
 * shadow pass). */
extern "C" void Sprite_DrawQuad(Ov007Sprite *sprite, u16 color, int alpha, int polygonId, int flags,
                                    s16 *offset) {
    int texelWidth = 0;
    u16 *tilemap;
    u16 repeatU = sprite->repeatU;
    u16 repeatV = sprite->repeatV;
    int texS = sprite->texS << 12;
    int texelHeight = 0;
    int texT = sprite->texT << 12;
    Ov007Texture *texture;
    int textureWidth;
    int quadWidth;
    int quadHeight;
    int useColors;

    if (flags & 8) {
        tilemap = sprite->tilemap;
    } else {
        tilemap = 0;
    }
    if (alpha == 0) {
        return;
    }
    texture = (Ov007Texture *)sprite->frames[sprite->frame];
    G3_Color(color);
    if (texture != 0) {
        texelWidth = 8 << texture->sizeS;
        texelHeight = 8 << texture->sizeT;
    }
    texture->BindTexImageParam(1, sprite->texRepeat, sprite->texFlip, sprite->texColor0);
    Texture_BindPalette(texture);
    textureWidth = texelWidth;
    REG_POLYGON_ATTR = sprite->polygonAttr | 0x80 | (polygonId << 24) | (alpha << 16);
    if (texture != 0) {
        if (repeatU == 1) {
            texelWidth = sprite->width;
        }
        if (repeatV == 1) {
            texelHeight = sprite->height;
        }
    }
    G3_PushMtx();
    quadWidth = sprite->worldWidth;
    quadHeight = sprite->worldHeight;
    G3_Translate(offset[0] + -quadWidth / 2, offset[1] + -quadHeight / 2, offset[2]);
    G3_Scale(FX_MUL(quadWidth, gSpriteQuadScale), FX_MUL(quadHeight, gSpriteQuadScale), FX32_ONE);
    if (((flags & 1) == 0) && ((flags & 2) == 0)) {
        Sprite_EmitCells(texelWidth, texelHeight, texS, texT, repeatU, repeatV, tilemap, textureWidth);
    } else {
        useColors = sprite->drawFlags & 2;
        G3_Begin(GX_BEGIN_QUADS);
        if (useColors) {
            G3_Color(sprite->cornerColors[0]);
        }
        G3_TexCoord(texS, texT);
        G3_Vtx(0, FX32_ONE, 0);
        if (useColors) {
            G3_Color(sprite->cornerColors[1]);
        }
        G3_TexCoord(texS, (texelHeight << 12) * repeatV + texT);
        G3_VtxYZ(0, 0);
        if (useColors) {
            G3_Color(sprite->cornerColors[2]);
        }
        G3_TexCoord((texelWidth << 12) * repeatU + texS, (texelHeight << 12) * repeatV + texT);
        G3_VtxXZ(FX32_ONE, 0);
        if (useColors) {
            G3_Color(sprite->cornerColors[3]);
        }
        G3_TexCoord((texelWidth << 12) * repeatU + texS, texT);
        G3_VtxYZ(FX32_ONE, 0);
        G3_End();
    }
    G3_PopMtx(1);
}
