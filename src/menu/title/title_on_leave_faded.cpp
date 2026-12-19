#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

void title_on_leave_faded(void)
{
    Ov007Work* work = g_menu_work;
    int choice = work->pending_choice;
    if (choice == MENU_CHOICE_FILE_SELECT) {
        work->choice_ready = 0;
        g_menu_work->pending_choice = 0;
        menu_open_file_select();
        return;
    }
    if (choice == MENU_CHOICE_REPLAY_OPENING) {
        work->states[STATES_SCREEN]->requested_state = SCREEN_TITLE_RESTART;
    } else {
        work->states[STATES_STEP]->requested_state = TITLE_CHOICE_READY;
    }
}
