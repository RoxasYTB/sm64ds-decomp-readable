#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "units.h"
#include "dsmt/figure_scene.h"
#include "dsmt/input_lock.h"
#include "dsmt/screen_fade.h"
#include "dsmt/title.h"

void Title_UpdateReturn(void) {
    Ov007Work *work = gMenuWork;
    int fromRestart = (work->states[STATES_SCREEN]->previousState == SCREEN_TITLE_RESTART);
    if (work->states[STATES_STEP]->stateTicks != 0)
        return;
    InputLock_Set(0);
    FigureScene_SetScreenBlend(FX32_CONST(1.0));
    if (fromRestart)
        RequestScreenFade(SCREEN_FADE_FROM_WHITE, SCREEN_FADE_FORWARD, Title_OnFadedIn);
    else
        RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL | SCREEN_FADE_FORWARD, Title_OnFadedIn);
}
