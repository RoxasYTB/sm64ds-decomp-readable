#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/title/title_screen.h"

#define TITLE_GROWTH_EASE_FRAMES 60

int Title_GetGrowthEase(int frame, int *out) {
    if (frame >= 0 && frame <= TITLE_GROWTH_EASE_FRAMES) {
        int progress;
        progress = ProgressRatio(frame, TITLE_GROWTH_EASE_FRAMES);
        int squared = (int)(((long long)progress * progress) >> 0xc);
        int fourthPower = (int)(((long long)squared * squared) >> 0xc);
        *out = FX32_ONE - fourthPower;
        return 1;
    }
    *out = 0;
    return 0;
}
