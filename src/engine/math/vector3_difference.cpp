#include "engine/math/vector3.h"
void vec3_sub(FxVec3* out, const FxVec3* a, const FxVec3* b)
{
    int angle_x = a->x, bx = b->x;
    int angle_z = a->z, bz = b->z;
    int angle_y = a->y, by = b->y;
    out->x = angle_x - bx;
    out->y = angle_y - by;
    out->z = angle_z - bz;
}
