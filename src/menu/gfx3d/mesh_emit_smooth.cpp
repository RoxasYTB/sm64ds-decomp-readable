#include "menu/util/fixed_point.h"
#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx3d/gfx3d.h"

#define SEND_VTX(point) G3_Vtx((s16)((point)->x >> shift), (s16)((point)->y >> shift), (s16)((point)->z >> shift))
#define SEND_NRM(normal) G3_Normal((normal)->x, (normal)->y, (normal)->z)
#define SEND_TEX(s, t) G3_TexCoord((s), (t))

void mesh_emit_smooth(
        VecFx32* points,
        Vector316* normals,
        s32* tex_offset_s,
        s32* tex_offset_t,
        s32 cell_columns,
        s32 cell_rows,
        s32 tex_s,
        s32 tex_t,
        s32 tex_step_s,
        s32 tex_step_t,
        s32 tex_scale_s,
        s32 tex_scale_t,
        s32 shift
)
{
    s32 row;
    s32 direction;
    s32 points_per_row;
    s32 row_tex_t;
    s32 top_tex_s;
    s32 bottom_tex_s;
    s32 row_start;
    s32 half_step_s;
    s64 tex_scale_s64;
    s64 tex_scale_t64;
    s32 row_bytes;
    s32 point_offset;
    Vector316* bottom_normal;
    s64 normal_x;
    s64 normal_y;
    s32 rounding;
    s32 normal_row_bytes;
    s32 column;
    Vector316* normal;

    points_per_row = cell_columns + 1;
    column = 0;
    row_tex_t = tex_t;
    direction = 1;
    if (points_per_row > 0) {
        normal = normals;
        do {
            tex_offset_s[column] = FX_MUL(normal->x, tex_scale_s);
            tex_offset_t[column] = FX_MUL(normal->y, tex_scale_t);
            column++;
            normal++;
        } while (column < points_per_row);
    }
    row = 0;
    if (cell_rows > 0) {
        normal_row_bytes = points_per_row * sizeof(Vector316);
        row_start = row;
        half_step_s = tex_step_s / 2;
        tex_scale_s64 = tex_scale_s;
        tex_scale_t64 = tex_scale_t;
        row_bytes = points_per_row * sizeof(VecFx32);
        do {
            s32 stripIndex;
            s32 top_offset_s;
            s32 bottom_offset_s;
            top_offset_s = (direction == 1) ? 0 : half_step_s;
            top_tex_s = tex_s + top_offset_s;
            bottom_offset_s = (direction == 1) ? half_step_s : 0;
            bottom_tex_s = tex_s + bottom_offset_s;
            G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
            for (stripIndex = 0; stripIndex < points_per_row; stripIndex++) {
                s32 stripColumn;
                s32 point_index;
                VecFx32* top;
                Vector316* top_normal;
                VecFx32* bottom;
                s32 top_tex_t;
                s32 bottom_tex_t;
                stripColumn = (direction == 1) ? stripIndex : (points_per_row - 1) - stripIndex;
                point_index = stripColumn + row_start;
                point_offset = point_index * sizeof(VecFx32);
                top = (VecFx32*)((u8*)points + point_offset);
                top_normal = (Vector316*)((u8*)normals + point_index * sizeof(Vector316));
                bottom_normal = (Vector316*)((u8*)top_normal + normal_row_bytes);
                top_tex_t = tex_offset_t[stripColumn];
                SEND_TEX(
                        top_tex_s + (tex_offset_s[stripColumn] + tex_step_s * stripColumn),
                        top_tex_t + row_tex_t
                );
                SEND_NRM(top_normal);
                SEND_VTX(top);
                rounding = FX_ROUND_HALF;
                normal_x = bottom_normal->x;
                tex_offset_s[stripColumn] = (s32)((normal_x * tex_scale_s64 + rounding) >> 12);
                normal_y = bottom_normal->y;
                tex_offset_t[stripColumn] = (s32)((normal_y * tex_scale_t64 + rounding) >> 12);
                bottom_tex_t = tex_offset_t[stripColumn];
                SEND_TEX(
                        bottom_tex_s + (tex_offset_s[stripColumn] + tex_step_s * stripColumn),
                        tex_step_t + (bottom_tex_t + row_tex_t)
                );
                SEND_NRM(bottom_normal);
                bottom = (VecFx32*)(row_bytes + (s32)top);
                SEND_VTX(bottom);
            }
            G3_End();
            row_tex_t += tex_step_t;
            direction = -direction;
            row_start += points_per_row;
            row++;
        } while (row < cell_rows);
    }
}
