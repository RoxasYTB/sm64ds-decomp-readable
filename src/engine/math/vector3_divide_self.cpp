#include "base_types.h"
#include "nitro/fx/fx_coprocessor.h"

#define S32_MAX_VALUE 0x7fffffff
#define S32_MIN_VALUE ((s32)0x80000000)

Vector3* vec3_div_scalar_in_place(Vector3* v, int s)
{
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
