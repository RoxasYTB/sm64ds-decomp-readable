//cpp
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {
/* Shrink curve: *out = 1 - (frame/60)^4 for frame in 0..60 (returns 1), else 0. */
int Title_GetGrowthEase(int frame, int *out) {
    if (frame >= 0 && frame <= 60) {
        int progress;
        progress = ProgressRatio(frame, 60);
        int squared = (int)(((long long)progress * progress) >> 0xc);
        int fourthPower = (int)(((long long)squared * squared) >> 0xc);
        *out = FX32_ONE - fourthPower;
        return 1;
    }
    *out = 0;
    return 0;
}
}
