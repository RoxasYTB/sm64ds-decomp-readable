#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {
int Item_GetStateProgress(Ov007Item *item, int flag, int lo, int hi) {
    int r = RangeRatio(item->state->stateTicks, lo, hi);
    if (flag)
        r = FX32_CONST(1.0) - r;
    return r;
}
}
