#include "menu/util/tween.h"
#include "menu/util/menu_math.h"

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
