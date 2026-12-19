#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

Ov007Tween *Tween_Create(s32 *out) {
    Ov007Tween *tween = (Ov007Tween *)MenuMem_AllocClear(0, sizeof(Ov007Tween));
    tween->out = out;
    Tween_Reset(tween);
    return tween;
}
