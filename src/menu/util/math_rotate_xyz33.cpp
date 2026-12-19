#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/util/menu_math.h"
#include "nitro/fx/fx_matrix33.h"

extern "C" void MTX_Concat33(const int *A, const int *B, int *dst);

void math_rotate_xyz33(Matrix3x3 *out, int angle_x, int angle_y, int angle_z) {
    Matrix3x3 rot;
    int angle_index;
    if (angle_x != 0) {
        angle_index = angle_x >> 4;
        MTX_RotX33_(&rot, FX_SinIdx(angle_index), FX_CosIdx(angle_index));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
    if (angle_y != 0) {
        angle_index = angle_y >> 4;
        MTX_RotY33_(&rot, FX_SinIdx(angle_index), FX_CosIdx(angle_index));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
    if (angle_z != 0) {
        angle_index = angle_z >> 4;
        MTX_RotZ33_(&rot, FX_SinIdx(angle_index), FX_CosIdx(angle_index));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
}
