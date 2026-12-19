#include "nitro/fx/fx_types.h"
#include "menu/doodle/picker.h"
#include "engine/math/matrix_2d.h"
#include "menu/doodle/doodle.h"

void Picker_TransformRest(Ov007Picker *self, struct Matrix2x2 *matrix) {
    int i;
    int j;
    int restX, restY;
    VecFx32 *rest;
    int x, y;
    int dx, dy;

    i = 0;
    if (self->groupCount <= 0)
        return;

    do {
        j = 0;
        if ((int)self->groups[i]->pointCount > 0) {
            do {
                rest = &self->groupPointCopies[i][j];
                restX = self->restPos.x;
                x = rest->x;
                restY = self->restPos.y;
                y = rest->y;
                dx = x - restX;
                dy = y - restY;
                rest->x = (FX_MUL(matrix->m00, dx) + FX_MUL(matrix->m01, dy)) + restX;
                j++;
                rest->y = (FX_MUL(matrix->m10, dx) + FX_MUL(matrix->m11, dy)) + self->restPos.y;
            } while (j < self->groups[i]->pointCount);
        }
        i++;
    } while (i < self->groupCount);
}
