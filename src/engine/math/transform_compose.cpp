#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

void matrix4_x3_from_scale_rotation_translation(
        Mat4x3* output,
        int sa,
        int sb,
        int sc,
        unsigned short angle_x,
        unsigned short angle_y,
        unsigned short angle_z,
        int tx,
        int ty,
        int tz
)
{
    int ia = angle_x >> 4;
    int ib = angle_y >> 4;
    int ic = angle_z >> 4;
    int a0 = FX_SinIdx(ia);
    int a1 = FX_CosIdx(ia);
    int b0 = FX_SinIdx(ib);
    int b1 = FX_CosIdx(ib);
    int c0 = FX_SinIdx(ic);
    int c1 = FX_CosIdx(ic);
    int p00 = (((s64)a0 * c0) >> 12);
    int p11 = (((s64)a1 * c1) >> 12);
    int p01 = (((s64)a0 * c1) >> 12);
    int p10 = (((s64)a1 * c0) >> 12);

    output->r.m[0][0] = (((s64)sa * (((s64)b1 * c1) >> 12)) >> 12);
    output->r.m[0][1] = (((s64)sa * (((s64)b1 * c0) >> 12)) >> 12);
    output->r.m[0][2] = (((s64)(-b0) * sa) >> 12);
    output->r.m[1][0] = FX_MUL(sb, FX_MUL(b0, p01) - p10);
    output->r.m[1][1] = FX_MUL(sb, p11 + FX_MUL(b0, p00));
    output->r.m[1][2] = (((s64)sb * (((s64)b1 * a0) >> 12)) >> 12);
    output->r.m[2][0] = FX_MUL(sc, p00 + FX_MUL(b0, p11));
    output->r.m[2][1] = FX_MUL(sc, FX_MUL(b0, p10) - p01);
    output->r.m[2][2] = (((s64)sc * (((s64)b1 * a1) >> 12)) >> 12);
    output->t.x = tx;
    output->t.y = ty;
    output->t.z = tz;
}
