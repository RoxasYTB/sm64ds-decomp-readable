#include "engine/math/vector3.h"
int* vec3_asr_in_place(Vector3* v, int sh)
{
    v->x >>= sh;
    v->y >>= sh;
    v->z >>= sh;
    return &v->x;
}
