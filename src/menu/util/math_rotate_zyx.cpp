#include "game/game_common.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/util/menu_math.h"

void math_rotate_zyx(union Mat4x3* matrix, int rx, int ry, int rz)
{
    union Mat4x3 t;
    int ix = (rx >> 4) * 2;
    int iy = (ry >> 4) * 2;
    int iz = (rz >> 4) * 2;
    MTX_RotZ43_(&t, FX_SinCosTable_[iz], FX_SinCosTable_[iz + 1]);
    MTX_Concat43(matrix, &t, matrix);
    MTX_RotY43_(&t, FX_SinCosTable_[iy], FX_SinCosTable_[iy + 1]);
    MTX_Concat43(matrix, &t, matrix);
    MTX_RotX43_(&t, FX_SinCosTable_[ix], FX_SinCosTable_[ix + 1]);
    MTX_Concat43(matrix, &t, matrix);
}
