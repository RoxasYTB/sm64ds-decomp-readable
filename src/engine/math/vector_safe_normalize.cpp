#include "engine/math/vector3.h"

int NormalizeVec3IfNonZero(Vector3 *v)
{
    VecFx32 normalized;
    if (v->x == 0 && v->y == 0 && v->z == 0)
        return 0;
    Vec3_NormalizeTo(&normalized, v);
    return 1;
}
