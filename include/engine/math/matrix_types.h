#ifndef SM64DS_MATH_MATRIX_H
#define SM64DS_MATH_MATRIX_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

typedef struct Matrix3x3 {
    fx32 m[3][3];
} Matrix3x3;

typedef union Matrix4x3 {
    fx32 m[12];
    struct {
        Matrix3x3 r;
        VecFx32 t;
    };
} Matrix4x3;

typedef char Matrix3x3_size_must_be_0x24[
    sizeof(Matrix3x3) == 0x24 ? 1 : -1
];
typedef char Matrix4x3_size_must_be_0x30[
    sizeof(Matrix4x3) == 0x30 ? 1 : -1
];

extern const Matrix4x3 IDENTITY_MATRIX4X3;

#endif
