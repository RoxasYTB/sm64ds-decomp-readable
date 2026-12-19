#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

Ov007VecTween *VecTween_Create(VecFx32 *out) {
    Ov007VecTween *vecTween = (Ov007VecTween *)MenuMem_AllocClear(0, sizeof(Ov007VecTween));
    vecTween->out = out;
    Tween_Reset((Ov007Tween *)vecTween);
    return vecTween;
}
