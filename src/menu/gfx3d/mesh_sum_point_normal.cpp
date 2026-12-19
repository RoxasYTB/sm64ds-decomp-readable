#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"
typedef short s16;

#define FACE_B_Y 4
#define FACE_B_Z 5

void mesh_sum_point_normal(s16 *sum, s16 *face_normals, int cell_columns, int cell_rows, int x, int y) {
    int even_row = (y & 1) == 0;
    int point_index = y * cell_columns + x;
    s16(*face_table)[3] = (s16(*)[3])face_normals;
    s16 *own_faces = face_table[NORMALS_PER_CELL * point_index];
    s16(*faces_here)[3] = (s16(*)[3])own_faces;

    sum[2] = 0;
    sum[1] = sum[2];
    sum[0] = sum[1];

    if (x > 0) {
        if (y > 0) {
            s16 *up_left_faces = faces_here[(-1 - cell_columns) * 2];
            if (even_row) {
                sum[0] += up_left_faces[0] + up_left_faces[3];
                sum[1] += up_left_faces[1] + up_left_faces[FACE_B_Y];
                sum[2] += up_left_faces[2] + up_left_faces[FACE_B_Z];
            } else {
                sum[0] += up_left_faces[3];
                sum[1] += up_left_faces[FACE_B_Y];
                sum[2] += up_left_faces[FACE_B_Z];
            }
        }
        if (y < cell_rows) {
            s16 *left_faces = faces_here[-NORMALS_PER_CELL];
            if (even_row) {
                sum[0] += left_faces[0] + left_faces[3];
                sum[1] += left_faces[1] + left_faces[FACE_B_Y];
                sum[2] += left_faces[2] + left_faces[FACE_B_Z];
            } else {
                sum[0] += left_faces[3];
                sum[1] += left_faces[FACE_B_Y];
                sum[2] += left_faces[FACE_B_Z];
            }
        }
    }

    if (x < cell_columns) {
        if (y > 0) {
            s16 *up_faces = faces_here[(0 - cell_columns) * 2];
            if (!even_row) {
                sum[0] += up_faces[3] + up_faces[0];
                sum[1] += up_faces[FACE_B_Y] + up_faces[1];
                sum[2] += up_faces[FACE_B_Z] + up_faces[2];
            } else {
                sum[0] += up_faces[0];
                sum[1] += up_faces[1];
                sum[2] += up_faces[2];
            }
        }
        if (y < cell_rows) {
            if (!even_row) {
                sum[0] += own_faces[3] + own_faces[0];
                sum[1] += own_faces[FACE_B_Y] + own_faces[1];
                sum[2] += own_faces[FACE_B_Z] + own_faces[2];
            } else {
                sum[0] += own_faces[0];
                sum[1] += own_faces[1];
                sum[2] += own_faces[2];
            }
        }
    }
}
