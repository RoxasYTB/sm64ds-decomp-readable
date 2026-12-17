#include "Ov007Tween.h"

extern void Tween_StepBlend(void *tween);

/* One frame of a scalar tween (modes as in Ov007Tween.h). Returns 1 once it
 * has arrived (state 3). */
int Tween_Update(Ov007Tween *tween) {
    s16 fraction;
    int value;
    int startValue;
    s32 *slot;

    if (tween->state == TWEEN_ARRIVED) {
        tween->state = TWEEN_DONE;
    } else if (tween->state == TWEEN_RUNNING) {
        switch (tween->mode) {
        case TWEEN_BLEND:
            fraction = tween->t;
            value = tween->to;
            startValue = tween->from;
            if (fraction < FX32_ONE) {
                if (fraction <= 0)
                    value = startValue;
                else
                    value = (int)(((s64)(FX32_ONE - fraction) * startValue + (s64)fraction * value) >> 12);
            }
            slot = tween->out;
            *slot = value;
            Tween_StepBlend(tween);
            break;
        case TWEEN_STEP: {
            int current;
            int target;
            int maxStep;
            int offset;
            int distance;
            int direction;
            int arrived; /* kept as a flag: setting the state inside the branch changes the code */

            current = *tween->out;
            target = tween->to;
            maxStep = tween->step;
            offset = target - current;
            if (offset >= 0)
                distance = offset;
            else
                distance = -offset;
            if (distance <= maxStep) {
                *tween->out = target;
                arrived = 1;
            } else {
                if (offset >= 0)
                    direction = 1;
                else
                    direction = -1;
                *tween->out = maxStep * direction + current;
                arrived = 0;
            }
            if (arrived != 0)
                tween->state = TWEEN_ARRIVED;
            break;
        }
        default:
            break;
        }
    }

    if (tween->state == TWEEN_DONE)
        return 1;
    return 0;
}
