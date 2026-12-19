#include "types.h"
#include "nitro/fx/fx_vec.h"

extern "C" {
void Vec3_Cross(Vector3 *out, Vector3 *a, Vector3 *b) {
    VecFx32 cross;
    VEC_CrossProduct(a, b, &cross);
    out->x = cross.x;
    out->y = cross.y;
    out->z = cross.z;
}

void Vec3_CrossInto(Vector3 *out, Vector3 *cross, Vector3 *a, Vector3 *b) {
    VEC_CrossProduct(a, b, cross);
    out->x = cross->x;
    out->y = cross->y;
    out->z = cross->z;
}

void Vec3_NormalizeTo(Vector3 *dst, Vector3 *src) {
    VEC_Normalize(src, src);
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}
}
