#include "nitro/fx/fx_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx2d/gfx2d.h"

void sprite_emit_cells(int width, int height, fx32 tex_s, fx32 tex_t, int repeat_u, int repeat_v,
                         u16 *tilemap, int tex_width) {
    int cols = width >> 3;
    int rows = height >> 3;
    long cell_width = FX_DivS32(FX32_ONE, cols);
    long cell_height = FX_DivS32(FX32_ONE, rows);

    if (tilemap == 0) {
        for (int row = 0; row < rows; row++) {
            fx32 cell_t = tex_t + row * (repeat_v << 15);
            fx32 y = cell_height * (rows - row);

            G3_Begin(GX_BEGIN_QUADS);
            for (int col = 0; col < cols; col++) {
                fx32 cell_s = tex_s + col * (repeat_u << 15);

                G3_TexCoord(cell_s, cell_t);
                G3_Vtx(cell_width * col, y, 0);
                G3_TexCoord(cell_s, cell_t + (repeat_v << 15));
                G3_VtxYZ(y - cell_height, 0);
                G3_TexCoord(cell_s + (repeat_u << 15), cell_t + (repeat_v << 15));
                G3_VtxXZ(cell_width * (col + 1), 0);
                G3_TexCoord(cell_s + (repeat_u << 15), cell_t);
                G3_VtxYZ(y, 0);
            }
            G3_End();
        }
    } else {
        G3_Begin(GX_BEGIN_QUADS);
        for (int row = 0; row < rows; row++) {
            fx32 y = cell_height * (rows - row);

            for (int col = 0; col < cols; col++) {
                u16 tile = tilemap[row * cols + col];

                if (tile != SPRITE_TILE_EMPTY && tex_width > 0) {
                    fx32 cell_s = FX_ModS32(tile, tex_width >> 3) << 15;
                    fx32 cell_t = FX_DivS32(tile, tex_width >> 3) << 15;

                    G3_TexCoord(cell_s, cell_t);
                    G3_Vtx(cell_width * col, y, 0);
                    G3_TexCoord(cell_s, cell_t + FX32_CONST(8));
                    G3_VtxYZ(y - cell_height, 0);
                    G3_TexCoord(cell_s + FX32_CONST(8), cell_t + FX32_CONST(8));
                    G3_VtxXZ(cell_width * (col + 1), 0);
                    G3_TexCoord(cell_s + FX32_CONST(8), cell_t);
                    G3_VtxYZ(y, 0);
                }
            }
        }
    }
    G3_End();
}
