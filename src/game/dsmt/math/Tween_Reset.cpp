#include "Ov007Tween.h"
#include "dsmt/math.h"

void Tween_Reset(Ov007Tween *tw) {
    tw->state = TWEEN_IDLE;
    tw->mode = TWEEN_BLEND;
    tw->step = 0;
    tw->t = 0;
}
