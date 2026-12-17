//cpp
#include "math/Matrix.h"
#include "nitro/fx/fx_trig.h"

extern "C" {
extern void MTX_RotX33_(Matrix3x3 *matrix, int sine, int cosine);
extern void MTX_RotY33_(Matrix3x3 *matrix, int sine, int cosine);
extern void MTX_RotZ33_(Matrix3x3 *matrix, int sine, int cosine);
extern void MTX_Concat33(const int *left, const int *right, int *dst);

/* out = out * RotX(angleX) * RotY(angleY) * RotZ(angleZ), skipping zero angles. */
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
}
