#include "engine/math/vector3.h"

int normalize_vec3_if_non_zero(Vector3 *v)
{
    VecFx32 normalized;
    if (v->x == 0 && v->y == 0 && v->z == 0)
        return 0;
    vec3_normalize_to(&normalized, v);
    return 1;
}
