#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/title/title_screen.h"

#define TITLE_GROWTH_EASE_FRAMES 60

int title_get_growth_ease(int frame, int *out) {
    if (frame >= 0 && frame <= TITLE_GROWTH_EASE_FRAMES) {
        int progress;
        progress = progress_ratio(frame, TITLE_GROWTH_EASE_FRAMES);
        int squared = (int)(((long long)progress * progress) >> 0xc);
        int fourth_power = (int)(((long long)squared * squared) >> 0xc);
        *out = FX32_ONE - fourth_power;
        return 1;
    }
    *out = 0;
    return 0;
}
