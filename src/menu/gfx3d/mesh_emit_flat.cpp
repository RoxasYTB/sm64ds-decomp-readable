#include "menu/gfx3d/menu_mesh.h"
#include "base_types.h"
#include "game/game_common.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx3d/gfx3d.h"

#define SEND_VTX(p) G3_Vtx(((p)->x >> shift), ((p)->y >> shift), ((p)->z >> shift))
#define SEND_NRM(q) G3_Normal((q)->x, (q)->y, (q)->z)

void mesh_emit_flat(VecFx32* points, Vector316* face_normals, s32 cell_columns, s32 cell_rows, s32 shift)
{
    s32 column, row;
    s32 direction;
    s32 points_per_row;
    s32 row_start;
    Vector316* normal;
    Vector316* second_normal;
    VecFx32 *top_left, *bottom_left, *top_right, *bottom_right;

    G3_Begin(GX_BEGIN_TRIANGLES);
    points_per_row = cell_columns + 1;
    direction = 1;
    for (row = 0; row < cell_rows; row++) {
        row_start = row * points_per_row;
        normal = face_normals + row * cell_columns * 2;
        for (column = 0; column < cell_columns; column++) {
            top_left = points + (row_start + column);
            bottom_left = top_left + points_per_row;
            top_right = top_left + 1;
            bottom_right = bottom_left + 1;
            second_normal = normal + 1;
            if (direction == 1) {
                SEND_NRM(normal);
                SEND_VTX(top_right);
                SEND_VTX(top_left);
                SEND_VTX(bottom_left);
                SEND_NRM(second_normal);
                SEND_VTX(bottom_left);
                SEND_VTX(bottom_right);
                SEND_VTX(top_right);
            } else if (direction == -1) {
                SEND_NRM(normal);
                SEND_VTX(bottom_left);
                SEND_VTX(bottom_right);
                SEND_VTX(top_left);
                SEND_NRM(second_normal);
                SEND_VTX(top_right);
                SEND_VTX(top_left);
                SEND_VTX(bottom_right);
            }
            normal += NORMALS_PER_CELL;
        }
        direction = -direction;
    }
    G3_End();
}
