#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

void title_restart_enter(void)
{
    g_menu_work->pending_choice = MENU_CHOICE_NONE;
}
