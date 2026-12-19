//cpp
#include "types.h"
#include "nitro/fx/fx_cp.h"

#define S32_MAX_VALUE 0x7fffffff /* a division by zero saturates to the extreme of the dividend's sign */
#define S32_MIN_VALUE ((s32)0x80000000)

Vector3 *Vec3_DivScalarInPlace(Vector3 *v, int s) {
    if (s == 0) {
        if (v->x > 0)
            v->x = S32_MAX_VALUE;
        else if (v->x < 0)
            v->x = S32_MIN_VALUE;
        if (v->y > 0)
            v->y = S32_MAX_VALUE;
        else if (v->y < 0)
            v->y = S32_MIN_VALUE;
        if (v->z > 0)
            v->z = S32_MAX_VALUE;
        else if (v->z < 0)
            v->z = S32_MIN_VALUE;
    } else {
        v->x = FX_Div(v->x, s);
        v->y = FX_Div(v->y, s);
        v->z = FX_Div(v->z, s);
    }
    return v;
}
