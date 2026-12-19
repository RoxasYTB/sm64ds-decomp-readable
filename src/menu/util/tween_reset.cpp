#include "menu/util/tween.h"
#include "menu/util/menu_math.h"

void tween_reset(Ov007Tween* tw)
{
    tw->state = TWEEN_IDLE;
    tw->mode = TWEEN_BLEND;
    tw->step = 0;
    tw->t = 0;
}
