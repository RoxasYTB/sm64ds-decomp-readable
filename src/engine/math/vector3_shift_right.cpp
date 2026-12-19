#include "engine/math/vector3.h"
void vec3_asr(FxVec3* d, FxVec3* s, int sh)
{
    int a = s->x;
    int b = s->y;
    int c = s->z;
    d->x = a >> sh;
    d->y = b >> sh;
    d->z = c >> sh;
}
