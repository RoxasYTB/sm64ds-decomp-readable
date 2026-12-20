#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_vector.h"
#include "engine/math/matrix_types.h"

extern "C" void matrix4_x3_blend(const Mat4x3* from, const Mat4x3* to, Mat4x3* dest, int t)
{
    FxVec3 vec_a;
    FxVec3 vec_b;
    FxVec3 vel_x;
    FxVec3 vel_y;
    FxVec3 vel_z;
    int la;
    int lb;
    int length;

    vec_a.x = from->r.m[1][0];
    vec_a.y = from->r.m[1][1];
    vec_a.z = from->r.m[1][2];
    vec_b.x = to->r.m[1][0];
    vec_b.y = to->r.m[1][1];
    vec_b.z = to->r.m[1][2];
    la = VEC_Mag(&vec_a);
    lb = VEC_Mag(&vec_b);
    length = la + FX_MUL(t, (lb - la));
    vel_y.x = vec_a.x + FX_MUL(t, (vec_b.x - vec_a.x));
    vel_y.y = vec_a.y + FX_MUL(t, (vec_b.y - vec_a.y));
    vel_y.z = vec_a.z + FX_MUL(t, (vec_b.z - vec_a.z));
    if (FX_MUL(vel_y.x, vel_y.x) + FX_MUL(vel_y.y, vel_y.y) + FX_MUL(vel_y.z, vel_y.z) == 0)
        return;
    VEC_Normalize(&vel_y, &vel_y);
    dest->r.m[1][0] = FX_MUL(vel_y.x, length);
    dest->r.m[1][1] = FX_MUL(vel_y.y, length);
    dest->r.m[1][2] = FX_MUL(vel_y.z, length);

    vec_a.x = from->r.m[0][0];
    vec_a.y = from->r.m[0][1];
    vec_a.z = from->r.m[0][2];
    vec_b.x = to->r.m[0][0];
    vec_b.y = to->r.m[0][1];
    vec_b.z = to->r.m[0][2];
    la = VEC_Mag(&vec_a);
    lb = VEC_Mag(&vec_b);
    length = la + FX_MUL(t, (lb - la));
    vel_x.x = vec_a.x + FX_MUL(t, (vec_b.x - vec_a.x));
    vel_x.y = vec_a.y + FX_MUL(t, (vec_b.y - vec_a.y));
    vel_x.z = vec_a.z + FX_MUL(t, (vec_b.z - vec_a.z));
    if (FX_MUL(vel_x.x, vel_x.x) + FX_MUL(vel_x.y, vel_x.y) + FX_MUL(vel_x.z, vel_x.z) == 0)
        return;
    VEC_Normalize(&vel_x, &vel_x);
    dest->r.m[0][0] = FX_MUL(vel_x.x, length);
    dest->r.m[0][1] = FX_MUL(vel_x.y, length);
    dest->r.m[0][2] = FX_MUL(vel_x.z, length);

    vec_a.x = from->r.m[2][0];
    vec_a.y = from->r.m[2][1];
    vec_a.z = from->r.m[2][2];
    vec_b.x = to->r.m[2][0];
    vec_b.y = to->r.m[2][1];
    vec_b.z = to->r.m[2][2];
    la = VEC_Mag(&vec_a);
    lb = VEC_Mag(&vec_b);
    length = la + FX_MUL(t, (lb - la));
    vel_z.x = vec_a.x + FX_MUL(t, (vec_b.x - vec_a.x));
    vel_z.y = vec_a.y + FX_MUL(t, (vec_b.y - vec_a.y));
    vel_z.z = vec_a.z + FX_MUL(t, (vec_b.z - vec_a.z));
    if (FX_MUL(vel_z.x, vel_z.x) + FX_MUL(vel_z.y, vel_z.y) + FX_MUL(vel_z.z, vel_z.z) == 0)
        return;

    vel_x.x = FX_MUL(vel_y.y, (vel_z.z - vel_y.z)) - FX_MUL(vel_y.z, (vel_z.y - vel_y.y));
    vel_x.y = FX_MUL(vel_y.z, (vel_z.x - vel_y.x)) - FX_MUL(vel_y.x, (vel_z.z - vel_y.z));
    vel_x.z = FX_MUL(vel_y.x, (vel_z.y - vel_y.y)) - FX_MUL(vel_y.y, (vel_z.x - vel_y.x));
    if (FX_MUL(vel_x.x, vel_x.x) + FX_MUL(vel_x.y, vel_x.y) + FX_MUL(vel_x.z, vel_x.z) == 0)
        return;
    vel_z.x = FX_MUL(vel_x.y, (vel_y.z - vel_x.z)) - FX_MUL(vel_x.z, (vel_y.y - vel_x.y));
    vel_z.y = FX_MUL(vel_x.z, (vel_y.x - vel_x.x)) - FX_MUL(vel_x.x, (vel_y.z - vel_x.z));
    vel_z.z = FX_MUL(vel_x.x, (vel_y.y - vel_x.y)) - FX_MUL(vel_x.y, (vel_y.x - vel_x.x));
    if (FX_MUL(vel_z.x, vel_z.x) + FX_MUL(vel_z.y, vel_z.y) + FX_MUL(vel_z.z, vel_z.z) == 0)
        return;

    VEC_Normalize(&vel_z, &vel_z);
    dest->r.m[2][0] = FX_MUL(vel_z.x, length);
    dest->r.m[2][1] = FX_MUL(vel_z.y, length);
    dest->r.m[2][2] = FX_MUL(vel_z.z, length);

    dest->t.x = from->t.x + FX_MUL(t, (to->t.x - from->t.x));
    dest->t.y = from->t.y + FX_MUL(t, (to->t.y - from->t.y));
    dest->t.z = from->t.z + FX_MUL(t, (to->t.z - from->t.z));
}
