#include "nitro/fx/fx_types.h"
#include "menu/doodle/picker.h"
#include "engine/math/matrix_2d.h"
#include "menu/doodle/doodle.h"

void picker_transform_rest(Ov007Picker* self, struct Matrix2x2* matrix)
{
    int i;
    int j;
    int rest_x, rest_y;
    VecFx32* rest;
    int x, y;
    int dx, dy;

    i = 0;
    if (self->group_count <= 0)
        return;

    do {
        j = 0;
        if ((int)self->groups[i]->point_count > 0) {
            do {
                rest = &self->group_point_copies[i][j];
                rest_x = self->rest_pos.x;
                x = rest->x;
                rest_y = self->rest_pos.y;
                y = rest->y;
                dx = x - rest_x;
                dy = y - rest_y;
                rest->x = (FX_MUL(matrix->m00, dx) + FX_MUL(matrix->m01, dy)) + rest_x;
                j++;
                rest->y = (FX_MUL(matrix->m10, dx) + FX_MUL(matrix->m11, dy)) + self->rest_pos.y;
            } while (j < self->groups[i]->point_count);
        }
        i++;
    } while (i < self->group_count);
}
