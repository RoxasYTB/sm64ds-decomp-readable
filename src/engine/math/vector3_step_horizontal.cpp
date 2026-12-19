#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/vector2_s16.h"

ShortVec2 g_short2_zero(0, 0);
ShortVec2 g_short2_one(1, 1);

void ShortVec2::set_diff(const short* a, const short* b)
{
    int ax = a[0], bx = b[0], ay = a[1], by = b[1];
    x = ax - bx;
    y = ay - by;
}

int approach_linear(FxVec3& dst, const FxVec3& target, int step)
{
    FxVec3 diff;
    FxVec3 scaled;
    if (step != 0) {
        vec3_sub(&diff, &dst, &target);
        int len = VEC_Mag(&diff);
        if (len == 0 || len <= step) {
            dst = target;
            return 1;
        }
        vec3_mul_scalar(&scaled, &diff, FX_Div(step, len));
        VEC_Subtract(&dst, &scaled, &dst);
    } else if (vec3_equal(&dst, &target)) {
        return 1;
    }
    return 0;
}

int vec3_approach_horz(FxVec3* out, FxVec3* a, int max_step)
{
    FxVec3 diff;
    FxVec3 scaled;
    int len;
    vec3_sub(&diff, out, a);
    diff.y = 0;
    len = vec3_horz_len(&diff);
    if (max_step != 0) {
        if (len == 0 || len <= max_step) {
            out->x = a->x;
            out->z = a->z;
            return 1;
        }
        {
            int s = FX_Div(max_step, len);
            vec3_mul_scalar(&scaled, &diff, s);
            VEC_Subtract(out, &scaled, out);
        }
    } else {
        if (len == 0)
            return 1;
    }
    return 0;
}
