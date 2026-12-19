#include "Ov007Tween.h"

void Tween_Reset(Ov007Tween *tw) {
    tw->state = TWEEN_IDLE;
    tw->mode = TWEEN_BLEND;
    tw->step = 0;
    tw->t = 0;
}
