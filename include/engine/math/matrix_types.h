#ifndef SM64DS_MATH_MATRIX_H
#define SM64DS_MATH_MATRIX_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

typedef struct Mat3x3 {
    fx32 m[3][3];
} Mat3x3;

typedef union Mat4x3 {
    fx32 m[12];
    struct {
        Mat3x3 r;
        VecFx32 t;
    };
} Mat4x3;

typedef char Matrix3X3SizeMustBe0x24[sizeof(Mat3x3) == 0x24 ? 1 : -1];
typedef char Matrix4X3SizeMustBe0x30[sizeof(Mat4x3) == 0x30 ? 1 : -1];

extern const Mat4x3 g_identity_matrix4x3;

#endif
