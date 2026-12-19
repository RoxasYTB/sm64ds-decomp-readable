#include "engine/math/vector3.h"
void vec3_lsl(FxVec3* d, const FxVec3* src_v3, int shift_bits)
{
    fx32 a = src_v3->x;
    fx32 b = src_v3->y;
    fx32 c = src_v3->z;
    d->x = a << shift_bits;
    d->y = b << shift_bits;
    d->z = c << shift_bits;
}
