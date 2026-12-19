#include "Ov007Tween.h"
#include "Ov007MenuMem.h"
#include "dsmt/math.h"

Ov007VecTween *VecTween_Create(VecFx32 *out) {
    Ov007VecTween *vecTween = (Ov007VecTween *)MenuMem_AllocClear(0, sizeof(Ov007VecTween));
    vecTween->out = out;
    Tween_Reset((Ov007Tween *)vecTween);
    return vecTween;
}
