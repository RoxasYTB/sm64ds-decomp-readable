#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/util/menu_math.h"
#include "nitro/fx/fx_matrix33.h"

extern "C" void MTX_Concat33(const int *A, const int *B, int *dst);

void Math_RotateXYZ33(Matrix3x3 *out, int angleX, int angleY, int angleZ) {
    Matrix3x3 rot;
    int angleIndex;
    if (angleX != 0) {
        angleIndex = angleX >> 4;
        MTX_RotX33_(&rot, FX_SinIdx(angleIndex), FX_CosIdx(angleIndex));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
    if (angleY != 0) {
        angleIndex = angleY >> 4;
        MTX_RotY33_(&rot, FX_SinIdx(angleIndex), FX_CosIdx(angleIndex));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
    if (angleZ != 0) {
        angleIndex = angleZ >> 4;
        MTX_RotZ33_(&rot, FX_SinIdx(angleIndex), FX_CosIdx(angleIndex));
        MTX_Concat33((const int *)out, &rot.m[0][0], (int *)out);
    }
}
