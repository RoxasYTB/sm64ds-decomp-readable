#include "engine/math/vector3.h"
void vec3_asr(FxVec3* d, FxVec3* src_v3, int shift_bits)
{
    int a = src_v3->x;
    int b = src_v3->y;
    int c = src_v3->z;
    d->x = a >> shift_bits;
    d->y = b >> shift_bits;
    d->z = c >> shift_bits;
}
