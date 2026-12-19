#pragma thumb on
#include "engine/math/matrix_2d.h"

void MTX_Rot22_(struct Matrix2x2* mtx, fx32 sinVal, fx32 cosVal)
{
    mtx->m00 = cosVal;
    mtx->m01 = sinVal;
    mtx->m10 = -sinVal;
    mtx->m11 = cosVal;
}
