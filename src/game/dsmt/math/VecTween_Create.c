#include "Ov007Tween.h"
#include "Ov007MenuMem.h"

extern void Tween_Reset(void *tween);
/* Allocates a vector tween bound to out, as Tween_Create does a scalar one. */
Ov007VecTween *VecTween_Create(VecFx32 *out) {
    Ov007VecTween *vecTween = MenuMem_AllocClear(0, sizeof(Ov007VecTween));
    vecTween->out = out;
    Tween_Reset(vecTween);
    return vecTween;
}
