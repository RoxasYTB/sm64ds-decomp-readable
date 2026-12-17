//cpp
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {
int Title_GetGrowthEase(int x, int *out) {
    if (x >= 0 && x <= 60) {
        int r;
        r = ProgressRatio(x, 60);
        int v = (int)(((long long)r * r) >> 0xc);
        int v2 = (int)(((long long)v * v) >> 0xc);
        *out = 0x1000 - v2;
        return 1;
    }
    *out = 0;
    return 0;
}
}
