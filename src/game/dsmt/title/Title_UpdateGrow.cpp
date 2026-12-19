#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {
extern void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);

#define TITLE_GROW_RISE_FRAMES 10
#define TITLE_GROW_END_FRAME 30
#define TITLE_GROW_OVERSHOOT 0x7d0

void Title_UpdateGrow(void)
{
    int ticks = gMenuWork->states[STATES_STEP]->stateTicks;
    if (ticks == 0)
        Title_StartModelAnim(0, 0, -1);

    if (ticks == TITLE_GROW_RISE_FRAMES)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_TITLE;

    if (ticks >= 0 && ticks <= TITLE_GROW_RISE_FRAMES) {
        int rise = ProgressRatio(ticks, TITLE_GROW_RISE_FRAMES);
        int riseSquared = (fx32)(((fx64)rise * rise) >> FX32_SHIFT);
        gMenuWork->modelGrowth = FX_MUL(riseSquared, FX32_ONE + TITLE_GROW_OVERSHOOT);
    } else if (ticks <= TITLE_GROW_END_FRAME) {
        int fall = FX32_CONST(1.0) - RangeRatio(ticks, TITLE_GROW_RISE_FRAMES, TITLE_GROW_END_FRAME);
        int fallSquared = (fx32)(((fx64)fall * fall) >> FX32_SHIFT);
        gMenuWork->modelGrowth = FX_MUL(fallSquared, TITLE_GROW_OVERSHOOT) + FX32_ONE;
    } else {
        gMenuWork->states[STATES_STEP]->requestedState = TITLE_IDLE;
    }

    if (gMenuWork->figureIndex == 1)
        gMenuWork->modelGrowth = FX32_ONE;
}
}
