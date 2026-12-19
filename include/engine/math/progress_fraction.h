#ifndef SM64DS_MATH_PROGRESSRATIO_H
#define SM64DS_MATH_PROGRESSRATIO_H

#include "nitro/fx/fx_types.h"

static inline int progress_ratio(int ticks, int frames) {
    if (ticks <= 0)
        return 0;
    if (ticks >= frames)
        return 0x1000;
    return FX_DivS32(ticks << 12, frames);
}

static inline int range_ratio(int v, int lo, int hi) {
    if (v <= lo)
        return 0;
    if (v >= hi)
        return 0x1000;
    return FX_DivS32((v - lo) << 12, hi - lo);
}

#endif
