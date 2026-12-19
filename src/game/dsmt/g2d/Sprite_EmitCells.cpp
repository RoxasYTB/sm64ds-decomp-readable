//cpp
#include "nitro/fx/fx.h"
#include "Ov007Sprite.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/gx/g3imm_cmd.h"

extern "C" {

/* Fills the unit square Sprite_DrawQuad has scaled onto a sprite with one
 * quad per 8x8-texel cell, top row first. Without a tile map the texture runs
 * on from (texS, texT), each cell advancing repeatU texels across and repeatV
 * down, and every row is its own QUADS list. With one, each cell draws the
 * 8x8 tile its map entry names (counted across a texture texWidth texels
 * wide); 0xffff leaves the cell empty.
 *
 * The cell steps are `long`, which is what NitroSDK's fx32 is. This
 * tree's fx32 is an `int`, and here the difference reaches the code: with an
 * int step the compiler turns the right edge into a second running
 * sum beside the left edge's, and the cartridge multiplies it out per cell. */
void Sprite_EmitCells(int width, int height, fx32 texS, fx32 texT, int repeatU, int repeatV,
                         u16 *tilemap, int texWidth) {
    int cols = width >> 3;
    int rows = height >> 3;
    long cellWidth = FX_DivS32(FX32_ONE, cols);
    long cellHeight = FX_DivS32(FX32_ONE, rows);

    if (tilemap == 0) {
        for (int row = 0; row < rows; row++) {
            fx32 cellT = texT + row * (repeatV << 15);
            fx32 y = cellHeight * (rows - row);

            G3_Begin(GX_BEGIN_QUADS);
            for (int col = 0; col < cols; col++) {
                fx32 cellS = texS + col * (repeatU << 15);

                G3_TexCoord(cellS, cellT);
                G3_Vtx(cellWidth * col, y, 0);
                G3_TexCoord(cellS, cellT + (repeatV << 15));
                G3_VtxYZ(y - cellHeight, 0);
                G3_TexCoord(cellS + (repeatU << 15), cellT + (repeatV << 15));
                G3_VtxXZ(cellWidth * (col + 1), 0);
                G3_TexCoord(cellS + (repeatU << 15), cellT);
                G3_VtxYZ(y, 0);
            }
            G3_End();
        }
    } else {
        G3_Begin(GX_BEGIN_QUADS);
        for (int row = 0; row < rows; row++) {
            fx32 y = cellHeight * (rows - row);

            for (int col = 0; col < cols; col++) {
                u16 tile = tilemap[row * cols + col];

                if (tile != SPRITE_TILE_EMPTY && texWidth > 0) {
                    fx32 cellS = FX_ModS32(tile, texWidth >> 3) << 15;
                    fx32 cellT = FX_DivS32(tile, texWidth >> 3) << 15;

                    G3_TexCoord(cellS, cellT);
                    G3_Vtx(cellWidth * col, y, 0);
                    G3_TexCoord(cellS, cellT + FX32_CONST(8));
                    G3_VtxYZ(y - cellHeight, 0);
                    G3_TexCoord(cellS + FX32_CONST(8), cellT + FX32_CONST(8));
                    G3_VtxXZ(cellWidth * (col + 1), 0);
                    G3_TexCoord(cellS + FX32_CONST(8), cellT);
                    G3_VtxYZ(y, 0);
                }
            }
        }
    }
    G3_End();
}
}
