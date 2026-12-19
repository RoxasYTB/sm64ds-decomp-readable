#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"

void file_select_show_action_buttons(void)
{
    if (g_menu_work->states[STATES_STEP]->state_ticks != 0)
        return;
    file_select_reset_slot_choice();
    g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_FILE_ACTIONS;
}
