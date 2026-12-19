#include "types.h"
#include "Ov007Tween.h"
#include "nitro/fx/fx_vec.h"

extern void Tween_StepBlend(void *self);

/* from at t <= 0, to at t >= FX32_CONST(1.0), between them the Q12 blend */
static inline int TweenLerp(int t, int from, int to) {
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            to = from;
        else
            to = (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
    }
    return to;
}

/* One frame of a vector tween: mode 0 blends *out from `from` to `to` by t
 * (then steps t, Tween_StepBlend), mode 1 moves *out toward `to` by
 * at most step. Returns 1 once it has arrived (state 3). */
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
            Tween_StepBlend(vecTween);
            break;

        case TWEEN_STEP: {
            VecFx32 *dst = vecTween->out;
            int step = vecTween->step;
            int ok; /* stays a flag: setting state inside the arm shrinks it (0x170) */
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
