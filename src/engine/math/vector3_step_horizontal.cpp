#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/vector2_s16.h"

Short2 gShort2Zero(0, 0);
Short2 gShort2One(1, 1);

void Short2::SetDiff(const short *a, const short *b) {
    int ax = a[0], bx = b[0], ay = a[1], by = b[1];
    x = ax - bx;
    y = ay - by;
}

int ApproachLinear(Vector3 &dst, const Vector3 &target, int step) {
    Vector3 diff;
    Vector3 scaled;
    if (step != 0) {
        Vec3_Sub(&diff, &dst, &target);
        int len = VEC_Mag(&diff);
        if (len == 0 || len <= step) {
            dst = target;
            return 1;
        }
        Vec3_MulScalar(&scaled, &diff, FX_Div(step, len));
        VEC_Subtract(&dst, &scaled, &dst);
    } else if (Vec3_Equal(&dst, &target)) {
        return 1;
    }
    return 0;
}

int Vec3_ApproachHorz(Vector3 *out, Vector3 *a, int maxStep) {
    Vector3 diff;
    Vector3 scaled;
    int len;
    Vec3_Sub(&diff, out, a);
    diff.y = 0;
    len = Vec3_HorzLen(&diff);
    if (maxStep != 0) {
        if (len == 0 || len <= maxStep) {
            out->x = a->x;
            out->z = a->z;
            return 1;
        }
        {
            int s = FX_Div(maxStep, len);
            Vec3_MulScalar(&scaled, &diff, s);
            VEC_Subtract(out, &scaled, out);
        }
    } else {
        if (len == 0) return 1;
    }
    return 0;
}
