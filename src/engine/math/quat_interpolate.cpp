#include "nitro/fx/fx_types.h"
#include "engine/math/quaternion_ops.h"

void quaternion_s_lerp(int *q0, int *q1, int t, int *out) {
    int u = FX32_ONE - t;
    out[0] = FX_MUL(q0[0], u) + FX_MUL(q1[0], t);
    out[1] = FX_MUL(q0[1], u) + FX_MUL(q1[1], t);
    out[2] = FX_MUL(q0[2], u) + FX_MUL(q1[2], t);
    out[3] = FX_MUL(q0[3], u) + FX_MUL(q1[3], t);
}
