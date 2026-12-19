#include "engine/math/vector3.h"
void vec3_sub(FxVec3* out, const FxVec3* a, const FxVec3* b)
{
    int ax = a->x, bx = b->x;
    int az = a->z, bz = b->z;
    int ay = a->y, by = b->y;
    out->x = ax - bx;
    out->y = ay - by;
    out->z = az - bz;
}
