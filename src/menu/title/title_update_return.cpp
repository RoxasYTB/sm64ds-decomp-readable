#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "engine/math/unit_scales.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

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
