#include "Ov007Tween.h"
#include "Ov007MenuMem.h"

extern void Tween_Reset(Ov007Tween *tw);

/* Allocates a scalar tween that drives *out and resets it (Tween_Reset). */
Ov007Tween *Tween_Create(s32 *out) {
    Ov007Tween *tween = MenuMem_AllocClear(0, sizeof(Ov007Tween));
    tween->out = out;
    Tween_Reset(tween);
    return tween;
}
