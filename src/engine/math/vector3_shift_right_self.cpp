#include "engine/math/vector3.h"
int *Vec3_AsrInPlace(Vector3 *v, int sh) {
    v->x >>= sh;
    v->y >>= sh;
    v->z >>= sh;
    return &v->x;
}
