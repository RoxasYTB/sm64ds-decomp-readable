#include "base_types.h"
#include "menu/util/tween.h"
#include "nitro/fx/fx_vector.h"
#include "menu/util/menu_math.h"

static inline int TweenLerp(int t, int from, int to) {
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            to = from;
        else
            to = (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
    }
    return to;
}

int VecTween_Update(Ov007VecTween *vecTween) {
    VecFx32 diff;
    if (vecTween->state == TWEEN_ARRIVED) {
        vecTween->state = TWEEN_DONE;
    }
    if (vecTween->state == TWEEN_RUNNING) {
        switch (vecTween->mode) {
        case TWEEN_BLEND:
            vecTween->out->x = TweenLerp(vecTween->t, vecTween->from.x, vecTween->to.x);
            vecTween->out->y = TweenLerp(vecTween->t, vecTween->from.y, vecTween->to.y);
            vecTween->out->z = TweenLerp(vecTween->t, vecTween->from.z, vecTween->to.z);
            Tween_StepBlend((Ov007Tween *)vecTween);
            break;

        case TWEEN_STEP: {
            VecFx32 *dst = vecTween->out;
            int step = vecTween->step;
            int ok;
            VEC_Subtract(&vecTween->to, dst, &diff);
            if (VEC_Mag(&diff) <= step) {
                *dst = vecTween->to;
                ok = 1;
            } else {
                VEC_Normalize(&diff, &diff);
                VEC_MultAdd(step, &diff, dst, dst);
                ok = 0;
            }
            if (ok) {
                vecTween->state = TWEEN_ARRIVED;
            }
            break;
        }
        }
    }

    return vecTween->state == TWEEN_DONE;
}
