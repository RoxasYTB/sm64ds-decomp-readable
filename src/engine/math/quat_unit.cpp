#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/quaternion_ops.h"

void quaternion_normalize(s32* q)
{
    s64 ss;
    s32 inv;
    ss = (s64)q[0] * q[0];
    ss += (s64)q[1] * q[1];
    ss += (s64)q[2] * q[2];
    ss += (s64)q[3] * q[3];
    inv = FX_InvSqrt((s32)(ss >> 12));
    q[0] = FX_MUL(inv, q[0]);
    q[1] = FX_MUL(inv, q[1]);
    q[2] = FX_MUL(inv, q[2]);
    q[3] = FX_MUL(inv, q[3]);
}
