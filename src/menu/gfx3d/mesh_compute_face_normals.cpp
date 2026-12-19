#include "menu/gfx3d/menu_mesh.h"
#include "game/game_common.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_types.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

static inline s16 fx12_round(int x)
{
    return (s16)((x + FX_ROUND_HALF) >> 12);
}

static inline int z_diff(int a, int b)
{
    return a - b;
}

#pragma opt_strength_reduction off
#pragma opt_loop_invariants off

void mesh_compute_face_normals(
        Vector316* out,
        int cell_columns,
        int cell_rows,
        const VecFx32* points,
        s16 cell_width,
        s16 cell_height
)
{
    Vector316* normal;
    int column;
    int row;
    int orientation;
    int point_stride;
    int row_start;
    int neg_width;
    int neg_height;
    int neg_width_height;
    int width;
    int height;
    int width_height;
    const VecFx32* cur_row;
    const VecFx32* next_row;
    const VecFx32* curr_right;
    const VecFx32* next_right;

    point_stride = cell_columns + 1;
    orientation = 1;
    normal = out;
    row = 0;
    if (cell_rows > 0) {
        width = cell_width;
        height = cell_height;
        row_start = 0;
        neg_width = -width;
        neg_height = -height;
        neg_width_height = neg_width * neg_height;
        int half_neg_width = neg_width / 2;
        int half_width = width / 2;
        width_height = width * height;
        do {
            cur_row = points + row_start;
            next_row = points + (row_start + point_stride);
            column = 0;
            if (cell_columns > 0) {
                do {
                    curr_right = cur_row + 1;
                    next_right = next_row + 1;
                    if (orientation == 1) {
                        int z_east = curr_right->z;
                        int first_cross = neg_width * z_diff(next_row->z, z_east);
                        int first_rise = z_diff(cur_row->z, z_east);
                        normal[0].x = fx12_round(-first_rise * neg_height);
                        normal[0].y = fx12_round((first_rise * half_neg_width) - first_cross);
                        normal[0].z = fx12_round(neg_width_height - half_neg_width);
                        int z_south = next_row->z;
                        int second_cross = width * z_diff(curr_right->z, z_south);
                        int second_rise = z_diff(next_right->z, z_south);
                        normal[1].x = fx12_round(-second_rise * height);
                        normal[1].y = fx12_round((second_rise * half_width) - second_cross);
                        normal[1].z = fx12_round(width_height - half_width);
                    } else {
                        int z_south = next_row->z;
                        int first_cross = width * z_diff(cur_row->z, z_south);
                        int first_rise = z_diff(next_right->z, z_south);
                        normal[0].x = fx12_round(-first_rise * height);
                        normal[0].y = fx12_round((first_rise * half_width) - first_cross);
                        normal[0].z = fx12_round(width_height - half_width);
                        int z_east = curr_right->z;
                        int second_cross = neg_width * z_diff(next_right->z, z_east);
                        int second_rise = z_diff(cur_row->z, z_east);
                        normal[1].x = fx12_round(-second_rise * neg_height);
                        normal[1].y = fx12_round((second_rise * half_neg_width) - second_cross);
                        normal[1].z = fx12_round(neg_width_height - half_neg_width);
                    }
                    next_row = next_right;
                    cur_row = curr_right;
                    normal += NORMALS_PER_CELL;
                    column = column + 1;
                } while (column < cell_columns);
            }
            orientation = -orientation;
            row_start = row_start + point_stride;
            row = row + 1;
        } while (row < cell_rows);
    }
    math_normalize_vectors16(out, cell_columns * cell_rows * 2, 0);
}
