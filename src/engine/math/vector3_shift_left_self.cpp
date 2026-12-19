#include "engine/math/vector3.h"
int* vec3_lsl_in_place(FxVec3* v, int sh)
{
    v->x <<= sh;
    v->y <<= sh;
    v->z <<= sh;
    return &v->x;
}
