#include "engine/math/vector3.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

void vec3_rotate_x(FxVec3* v, short angle)
{
    unsigned int index = (unsigned short)angle >> 4;
    short s = FX_SinIdx(index);
    short c = FX_CosIdx(index);
    int z = v->z;
    int y = v->y;
    int ny = FX_MUL(c, y) - FX_MUL(s, z);
    int nz = FX_MUL(s, y) + FX_MUL(c, z);
    v->y = ny;
    v->z = nz;
}

void vec3_rotate_y(FxVec3* v, short angle)
{
    unsigned int index = (unsigned short)angle >> 4;
    short s = FX_SinIdx(index);
    short c = FX_CosIdx(index);
    int x = v->x;
    int z = v->z;
    int nx = FX_MUL(c, x) + FX_MUL(s, z);
    int nz = FX_MUL(c, z) - FX_MUL(s, x);
    v->x = nx;
    v->z = nz;
}

void vec3_rotate_z(FxVec3* v, int angle)
{
    int index = (unsigned short)angle >> 4;
    int s = FX_SinIdx(index);
    int c = FX_CosIdx(index);
    int x = v->x;
    int y = v->y;
    v->x = FX_MUL(c, x) - FX_MUL(s, y);
    v->y = FX_MUL(s, x) + FX_MUL(c, y);
}
