#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

void title_restart_update(void)
{
    g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_TITLE;
}
