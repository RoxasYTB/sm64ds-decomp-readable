#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/doodle/picker.h"
#include "menu/core/menu_input_lock.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

void picker_show_enter(void)
{
    Ov007MenuState* picker = picker_scene_get_main_state();
    picker->requested_state = PICKER_MAIN_FADE_TO_EDIT;
    if (g_menu_work->states[STATES_SCREEN]->previous_state != SCREEN_PICKER_ENTRY)
        g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_PICKER_SHOW;
    input_lock_clear(0);
}
