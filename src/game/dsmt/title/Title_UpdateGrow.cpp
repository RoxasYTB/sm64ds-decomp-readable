//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {

extern void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);

/* TITLE_GROW: the figure pops in. Over 10 frames its growth overshoots to
 * about 1.5 (quadratic ease-in), over the next 20 it settles back to 1, and
 * the title goes idle; the buttons come in at frame 10. Yoshi's figure
 * (figureIndex 1) does not pop: it stays at full size. */
void Title_UpdateGrow(void)
{
    int ticks = gMenuWork->states[STATES_STEP]->stateTicks;
    if (ticks == 0)
        Title_StartModelAnim(0, 0, -1);

    if (ticks == 10)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_TITLE;

    if (ticks >= 0 && ticks <= 10) {
        int rise = ProgressRatio(ticks, 10);
        int riseSquared = (fx32)(((fx64)rise * rise) >> FX32_SHIFT);
        gMenuWork->modelGrowth = FX_MUL(riseSquared, 0x17d0);
    } else if (ticks <= 30) {
        int fall = 0x1000 - RangeRatio(ticks, 10, 30);
        int fallSquared = (fx32)(((fx64)fall * fall) >> FX32_SHIFT);
        gMenuWork->modelGrowth = FX_MUL(fallSquared, 0x7d0) + FX32_ONE;
    } else {
        gMenuWork->states[STATES_STEP]->requestedState = TITLE_IDLE;
    }

    if (gMenuWork->figureIndex == 1)
        gMenuWork->modelGrowth = FX32_ONE;
}
}
