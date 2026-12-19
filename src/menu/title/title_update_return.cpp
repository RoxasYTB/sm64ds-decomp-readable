#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "engine/math/unit_scales.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void title_update_return(void)
{
    Ov007Work* work = g_menu_work;
    int from_restart = (work->states[STATES_SCREEN]->previous_state == SCREEN_TITLE_RESTART);
    if (work->states[STATES_STEP]->state_ticks != 0)
        return;
    input_lock_set(0);
    figure_scene_set_screen_blend(FX32_CONST(1.0));
    if (from_restart)
        request_screen_fade(SCREEN_FADE_FROM_WHITE, SCREEN_FADE_FORWARD, title_on_faded_in);
    else
        request_screen_fade(
                SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL | SCREEN_FADE_FORWARD, title_on_faded_in
        );
}
