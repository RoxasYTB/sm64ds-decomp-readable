#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

void matrix4_x3_from_scale_rotation_translation(
        Mat4x3* output,
        int scale_x,
        int scale_y,
        int scale_z,
        unsigned short angle_x,
        unsigned short angle_y,
        unsigned short angle_z,
        int tx,
        int ty,
        int tz
)
{
    int index_x = angle_x >> 4;
    int index_y = angle_y >> 4;
    int index_z = angle_z >> 4;
    s32 sin_x = FX_SinIdx(index_x);
    s32 cos_x = FX_CosIdx(index_x);
    s32 sin_y = FX_SinIdx(index_y);
    s32 cos_y = FX_CosIdx(index_y);
    s32 sin_z = FX_SinIdx(index_z);
    s32 cos_z = FX_CosIdx(index_z);
    s32 p00 = (((s64)sin_x * sin_z) >> 12);
    s32 p11 = (((s64)cos_x * cos_z) >> 12);
    s32 p01 = (((s64)sin_x * cos_z) >> 12);
    s32 p10 = (((s64)cos_x * sin_z) >> 12);

    output->r.m[0][0] = (((s64)scale_x * (((s64)cos_y * cos_z) >> 12)) >> 12);
    output->r.m[0][1] = (((s64)scale_x * (((s64)cos_y * sin_z) >> 12)) >> 12);
    output->r.m[0][2] = (((s64)(-sin_y) * scale_x) >> 12);
    output->r.m[1][0] = FX_MUL(scale_y, FX_MUL(sin_y, p01) - p10);
    output->r.m[1][1] = FX_MUL(scale_y, p11 + FX_MUL(sin_y, p00));
    output->r.m[1][2] = (((s64)scale_y * (((s64)cos_y * sin_x) >> 12)) >> 12);
    output->r.m[2][0] = FX_MUL(scale_z, p00 + FX_MUL(sin_y, p11));
    output->r.m[2][1] = FX_MUL(scale_z, FX_MUL(sin_y, p10) - p01);
    output->r.m[2][2] = (((s64)scale_z * (((s64)cos_y * cos_x) >> 12)) >> 12);
    output->t.x = tx;
    output->t.y = ty;
    output->t.z = tz;
}
