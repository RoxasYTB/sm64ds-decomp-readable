#include "base_types.h"
#include "menu/util/tween.h"
#include "nitro/fx/fx_vector.h"
#include "menu/util/menu_math.h"

static inline int tween_lerp(int t, int from, int to)
{
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            to = from;
        else
            to = (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
    }
    return to;
}

int vec_tween_update(Ov007VecTween* vec_tween)
{
    VecFx32 diff;
    if (vec_tween->state == TWEEN_ARRIVED) {
        vec_tween->state = TWEEN_DONE;
    }
    if (vec_tween->state == TWEEN_RUNNING) {
        switch (vec_tween->mode) {
            case TWEEN_BLEND:
                vec_tween->out->x = tween_lerp(vec_tween->t, vec_tween->from.x, vec_tween->to.x);
                vec_tween->out->y = tween_lerp(vec_tween->t, vec_tween->from.y, vec_tween->to.y);
                vec_tween->out->z = tween_lerp(vec_tween->t, vec_tween->from.z, vec_tween->to.z);
                tween_step_blend((Ov007Tween*)vec_tween);
                break;

            case TWEEN_STEP: {
                VecFx32* dst = vec_tween->out;
                int step = vec_tween->step;
                int ok;
                VEC_Subtract(&vec_tween->to, dst, &diff);
                if (VEC_Mag(&diff) <= step) {
                    *dst = vec_tween->to;
                    ok = 1;
                } else {
                    VEC_Normalize(&diff, &diff);
                    VEC_MultAdd(step, &diff, dst, dst);
                    ok = 0;
                }
                if (ok) {
                    vec_tween->state = TWEEN_ARRIVED;
                }
                break;
            }
        }
    }

    return vec_tween->state == TWEEN_DONE;
}
