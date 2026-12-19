#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_input_lock.h"
#include "menu/doodle/doodle.h"

void picker_draw_enter(void)
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* menu_state = work->states[STATES_BUTTONS];

    if (menu_state->current_state != BUTTONS_PICKER_ENTRY || work->transition_mode != 0)
        menu_state->requested_state = BUTTONS_PICKER_DRAW;

    work = g_menu_work;
    if (work->states[STATES_SCREEN]->previous_state != SCREEN_PICKER_ENTRY)
        work->states[STATES_STEP]->current_state = 0;
    else
        work->states[STATES_STEP]->current_state = 1;

    input_lock_set(0);
}
