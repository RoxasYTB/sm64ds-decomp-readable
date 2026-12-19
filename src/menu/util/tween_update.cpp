#include "menu/util/tween.h"
#include "menu/util/menu_math.h"

int tween_update(Ov007Tween* tween)
{
    s16 fraction;
    int value;
    int start_value;
    s32* slot;

    if (tween->state == TWEEN_ARRIVED) {
        tween->state = TWEEN_DONE;
    } else if (tween->state == TWEEN_RUNNING) {
        switch (tween->mode) {
            case TWEEN_BLEND:
                fraction = tween->t;
                value = tween->to;
                start_value = tween->from;
                if (fraction < FX32_ONE) {
                    if (fraction <= 0)
                        value = start_value;
                    else
                        value = (int)(((s64)(FX32_ONE - fraction) * start_value + (s64)fraction * value) >> 12
                        );
                }
                slot = tween->out;
                *slot = value;
                tween_step_blend(tween);
                break;
            case TWEEN_STEP: {
                int current;
                int target;
                int max_step;
                int offset;
                int distance;
                int direction;
                int arrived;

                current = *tween->out;
                target = tween->to;
                max_step = tween->step;
                offset = target - current;
                if (offset >= 0)
                    distance = offset;
                else
                    distance = -offset;
                if (distance <= max_step) {
                    *tween->out = target;
                    arrived = 1;
                } else {
                    if (offset >= 0)
                        direction = 1;
                    else
                        direction = -1;
                    *tween->out = max_step * direction + current;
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
