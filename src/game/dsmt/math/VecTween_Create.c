#include "Ov007Tween.h"
#include "Ov007MenuMem.h"

extern void Tween_Reset(void *tween);
Ov007VecTween *VecTween_Create(VecFx32 *out) {
    Ov007VecTween *vecTween = MenuMem_AllocClear(0, sizeof(Ov007VecTween));
    vecTween->out = out;
    Tween_Reset(vecTween);
    return vecTween;
}
