#include "engine/math/vector3.h"
#include "nitro/fx/fx_vector.h"

void vec3_cross(Vector3 *out, Vector3 *a, Vector3 *b) {
    VecFx32 cross;
    VEC_CrossProduct(a, b, &cross);
    out->x = cross.x;
    out->y = cross.y;
    out->z = cross.z;
}

void vec3_cross_into(Vector3 *out, VecFx32 *cross, VecFx32 *a, VecFx32 *b) {
    VEC_CrossProduct(a, b, cross);
    out->x = cross->x;
    out->y = cross->y;
    out->z = cross->z;
}

void vec3_normalize_to(VecFx32 *dst, VecFx32 *src) {
    VEC_Normalize(src, src);
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}
