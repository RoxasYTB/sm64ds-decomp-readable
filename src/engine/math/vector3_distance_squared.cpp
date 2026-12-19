#include "engine/math/vector3.h"

s64 vec3_distance_squared(const FxVec3* a, const FxVec3* b)
{
    s64 acc = (s64)(a->x - b->x) * (a->x - b->x);
    acc += (s64)(a->y - b->y) * (a->y - b->y);
    acc += (s64)(a->z - b->z) * (a->z - b->z);
    return acc >> 12;
}
