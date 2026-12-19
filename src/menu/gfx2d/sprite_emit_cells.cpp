#include "nitro/fx/fx_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx2d/gfx2d.h"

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
