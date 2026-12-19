#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

Ov007Tween *tween_create(s32 *out) {
    Ov007Tween *tween = (Ov007Tween *)menu_mem_alloc_clear(0, sizeof(Ov007Tween));
    tween->out = out;
    tween_reset(tween);
    return tween;
}
