#include "engine/math/vector3.h"
void Vec3_Asr(Vector3 *d, Vector3 *s, int sh) {
    int a = s->x;
    int b = s->y;
    int c = s->z;
    d->x = a >> sh;
    d->y = b >> sh;
    d->z = c >> sh;
}
