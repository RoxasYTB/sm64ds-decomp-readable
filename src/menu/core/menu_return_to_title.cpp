#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"

void menu_return_to_title(void)
{
    g_menu_work->pending_bg_mode = 1;
    g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_TITLE;
}
