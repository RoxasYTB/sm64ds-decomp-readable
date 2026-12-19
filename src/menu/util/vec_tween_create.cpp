#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

Ov007VecTween *vec_tween_create(VecFx32 *out) {
    Ov007VecTween *vec_tween = (Ov007VecTween *)menu_mem_alloc_clear(0, sizeof(Ov007VecTween));
    vec_tween->out = out;
    tween_reset((Ov007Tween *)vec_tween);
    return vec_tween;
}
