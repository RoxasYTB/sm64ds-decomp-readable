#include "base_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx2d/menu_texture.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx2d/menu_texture_loader.h"

void Ov007Sprite::DrawQuad(u16 color, int alpha, int polygonId, int flags, s16 *offset) {
    int texelWidth = 0;
    u16 *tilemap;
    u16 repeatU = this->repeatU;
    u16 repeatV = this->repeatV;
    int texS = this->texS << 12;
    int texelHeight = 0;
    int texT = this->texT << 12;
    Ov007Texture *texture;
    int textureWidth;
    int quadWidth;
    int quadHeight;
    int useColors;

    if (flags & 8) {
        tilemap = this->tilemap;
    } else {
        tilemap = 0;
    }
    if (alpha == 0) {
        return;
    }
    texture = (Ov007Texture *)frames[frame];
    G3_Color(color);
    if (texture != 0) {
        texelWidth = 8 << texture->sizeS;
        texelHeight = 8 << texture->sizeT;
    }
    texture->BindTexImageParam(1, texRepeat, texFlip, texColor0);
    texture->BindPalette();
    textureWidth = texelWidth;
    REG_POLYGON_ATTR = polygonAttr | 0x80 | (polygonId << 24) | (alpha << 16);
    if (texture != 0) {
        if (repeatU == 1) {
            texelWidth = width;
        }
        if (repeatV == 1) {
            texelHeight = height;
        }
    }
    G3_PushMtx();
    quadWidth = worldWidth;
    quadHeight = worldHeight;
    G3_Translate(offset[0] + -quadWidth / 2, offset[1] + -quadHeight / 2, offset[2]);
    G3_Scale(FX_MUL(quadWidth, gSpriteQuadScale), FX_MUL(quadHeight, gSpriteQuadScale), FX32_ONE);
    if (((flags & 1) == 0) && ((flags & 2) == 0)) {
        Sprite_EmitCells(texelWidth, texelHeight, texS, texT, repeatU, repeatV, tilemap, textureWidth);
    } else {
        useColors = drawFlags & 2;
        G3_Begin(GX_BEGIN_QUADS);
        if (useColors) {
            G3_Color(cornerColors[0]);
        }
        G3_TexCoord(texS, texT);
        G3_Vtx(0, FX32_ONE, 0);
        if (useColors) {
            G3_Color(cornerColors[1]);
        }
        G3_TexCoord(texS, (texelHeight << 12) * repeatV + texT);
        G3_VtxYZ(0, 0);
        if (useColors) {
            G3_Color(cornerColors[2]);
        }
        G3_TexCoord((texelWidth << 12) * repeatU + texS, (texelHeight << 12) * repeatV + texT);
        G3_VtxXZ(FX32_ONE, 0);
        if (useColors) {
            G3_Color(cornerColors[3]);
        }
        G3_TexCoord((texelWidth << 12) * repeatU + texS, texT);
        G3_VtxYZ(FX32_ONE, 0);
        G3_End();
    }
    G3_PopMtx(1);
}
