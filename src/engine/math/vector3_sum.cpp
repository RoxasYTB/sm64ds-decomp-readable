#include "base_types.h"

extern "C" {
void vec3_add(VecFx32* out, const VecFx32* a, const VecFx32* b)
{
    int angle_x = a->x, bx = b->x;
    int angle_z = a->z, bz = b->z;
    int angle_y = a->y, by = b->y;
    out->x = angle_x + bx;
    out->y = angle_y + by;
    out->z = angle_z + bz;
}
}
