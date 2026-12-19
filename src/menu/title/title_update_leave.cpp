#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void title_update_leave(void)
{
    Ov007Work* work = g_menu_work;
    if (work->states[STATES_STEP]->state_ticks != 0)
        return;
    {
        int choice = work->pending_choice;
        if (choice == MENU_CHOICE_REPLAY_OPENING) {
            request_screen_fade(SCREEN_FADE_FROM_WHITE, 0, title_on_leave_faded);
        } else {
            if (choice == MENU_CHOICE_UNUSED_A || choice == MENU_CHOICE_UNUSED_B) {
                request_screen_fade(SCREEN_FADE_FROM_BLACK, 0, title_on_leave_faded);
            } else {
                request_screen_fade(SCREEN_FADE_FROM_WHITE, 0, title_on_leave_faded);
            }
            g_menu_work->callback(MENU_CMD_STOP_MUSIC);
        }
    }
    input_lock_set(0);
}
