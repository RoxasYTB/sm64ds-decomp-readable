#include "Ov007Tween.h"

/* Mode 0 step, shared by the scalar and vector tweens: advances t by step
 * and, once t has reached FX32_ONE, holds it there and sets state 2. */
void Tween_StepBlend(Ov007Tween *tw) {
    short value = tw->t;

    if (value >= FX32_ONE) {
        tw->t = FX32_ONE;
        tw->state = TWEEN_ARRIVED;
        return;
    }

    {
        int speed = tw->step;
        short *pos = &tw->t;
        short old = *pos;

        speed <<= 16;
        *pos = old + (speed >> 16);
    }
}
