#include "engine/math/quaternion_ops.h"

#define QUAT_FX_MUL(a, b) ((s32)(((a) * (b) + 0x800) >> 12))

void quaternion_multiply(Quaternion* q1, Quaternion* q2, Quaternion* out)
{
    s64 x2 = q2->x, x1 = q1->x;
    s64 w2 = q2->w, w1 = q1->w;
    s64 y2 = q2->y, y1 = q1->y;
    s64 z2 = q2->z, z1 = q1->z;
    out->x = QUAT_FX_MUL(w1, x2) + QUAT_FX_MUL(x1, w2) + QUAT_FX_MUL(y1, z2) - QUAT_FX_MUL(z1, y2);
    out->y = QUAT_FX_MUL(w1, y2) + QUAT_FX_MUL(y1, w2) + QUAT_FX_MUL(z1, x2) - QUAT_FX_MUL(x1, z2);
    out->z = QUAT_FX_MUL(w1, z2) + QUAT_FX_MUL(z1, w2) + QUAT_FX_MUL(x1, y2) - QUAT_FX_MUL(y1, x2);
    out->w = QUAT_FX_MUL(w1, w2) - QUAT_FX_MUL(x1, x2) - QUAT_FX_MUL(y1, y2) - QUAT_FX_MUL(z1, z2);
}
