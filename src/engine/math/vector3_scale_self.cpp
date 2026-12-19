#include "nitro/fx/fx_types.h"
#include "engine/math/vector3.h"
void Vec3_MulScalarInPlace(Vector3 *v, int s) {
    v->x = FX_MUL(v->x, s);
    v->y = FX_MUL(v->y, s);
    v->z = FX_MUL(v->z, s);
}
