#ifndef SM64DS_MATRIX2X2_H
#define SM64DS_MATRIX2X2_H

#include "base_types.h"

struct Mat2x2 {
    s32 m00;
    s32 m01;
    s32 m10;
    s32 m11;
};

typedef char Matrix2X2SizeMustBe0x10[sizeof(struct Mat2x2) == 0x10 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Rot22_(struct Mat2x2* mtx, fx32 sinVal, fx32 cosVal);

#ifdef __cplusplus
}
#endif

#endif
