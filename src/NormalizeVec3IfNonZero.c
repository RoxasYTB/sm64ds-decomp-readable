#include "common.h"

extern void Vec3_NormalizeTo(Vector3 *dst, Vector3 *src);

int NormalizeVec3IfNonZero(Vector3 *v)
{
    Vector3 normalized;
    if (v->x == 0 && v->y == 0 && v->z == 0)
        return 0;
    Vec3_NormalizeTo(&normalized, v);
    return 1;
}
