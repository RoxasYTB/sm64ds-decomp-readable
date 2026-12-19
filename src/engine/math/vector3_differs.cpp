#include "engine/math/vector3.h"
int vec3_not_equal(const FxVec3* a, const FxVec3* b)
{
    if (a->x != b->x || a->y != b->y || a->z != b->z)
        return 1;
    return 0;
}
