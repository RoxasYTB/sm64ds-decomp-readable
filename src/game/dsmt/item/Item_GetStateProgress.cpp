#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"
#include "dsmt/item.h"

int Ov007Item::GetStateProgress(int flag, int lo, int hi) {
    int r = RangeRatio(state->stateTicks, lo, hi);
    if (flag)
        r = FX32_CONST(1.0) - r;
    return r;
}
