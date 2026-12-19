#include "engine/math/vector3.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

void vec3_rotate_x(FxVec3* v, short angle)
{
    unsigned int index = (unsigned short)angle >> 4;
    short sin_v = FX_SinIdx(index);
    short c = FX_CosIdx(index);
    int z = v->z;
    int y = v->y;
    int ny = FX_MUL(c, y) - FX_MUL(sin_v, z);
    int out_z = FX_MUL(sin_v, y) + FX_MUL(c, z);
    v->y = ny;
    v->z = out_z;
}

void vec3_rotate_y(FxVec3* v, short angle)
{
    unsigned int index = (unsigned short)angle >> 4;
    short sin_v = FX_SinIdx(index);
    short c = FX_CosIdx(index);
    int x = v->x;
    int z = v->z;
    int nx = FX_MUL(c, x) + FX_MUL(sin_v, z);
    int out_z = FX_MUL(c, z) - FX_MUL(sin_v, x);
    v->x = nx;
    v->z = out_z;
}

void vec3_rotate_z(FxVec3* v, int angle)
{
    int index = (unsigned short)angle >> 4;
    int sin_v = FX_SinIdx(index);
    int c = FX_CosIdx(index);
    int x = v->x;
    int y = v->y;
    v->x = FX_MUL(c, x) - FX_MUL(sin_v, y);
    v->y = FX_MUL(sin_v, x) + FX_MUL(c, y);
}
