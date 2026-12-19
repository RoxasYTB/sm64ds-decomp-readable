#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"

void menu_open_file_select(void)
{
    g_menu_work->pending_bg_mode = MENU_BGMODE_FILE_SELECT;
    g_menu_work->pending_choice = MENU_CHOICE_NONE;
    g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_FILE_SELECT;
    g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_FILE_ACTIONS;
}
