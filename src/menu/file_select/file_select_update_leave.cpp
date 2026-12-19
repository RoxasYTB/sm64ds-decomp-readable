#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_screen_fade.h"

#define FILE_LEAVE_FADE_DELAY_FRAMES 30

void file_select_update_leave(void)
{
    Ov007Work* work = g_menu_work;
    if (work->states[STATES_STEP]->state_ticks == 0) {
        input_lock_set(0);
    }
    work = g_menu_work;
    if (work->states[STATES_STEP]->state_ticks != FILE_LEAVE_FADE_DELAY_FRAMES)
        return;
    if (work->pending_choice == MENU_CHOICE_NONE) {
        request_screen_fade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, menu_return_to_title);
    } else {
        request_screen_fade(SCREEN_FADE_FROM_WHITE, 0, file_select_on_leave_faded);
    }
    g_menu_work->callback(MENU_CMD_STOP_MUSIC);
}
