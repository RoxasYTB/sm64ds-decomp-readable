#include "base_types.h"

extern "C" {
void vec3_add(VecFx32 *out, const VecFx32 *a, const VecFx32 *b) {
    int ax = a->x, bx = b->x;
    int az = a->z, bz = b->z;
    int ay = a->y, by = b->y;
    out->x = ax + bx;
    out->y = ay + by;
    out->z = az + bz;
}
}
