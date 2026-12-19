#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_screen_fade.h"

#define FILE_LEAVE_FADE_DELAY_FRAMES 30

void FileSelect_UpdateLeave(void) {
    Ov007Work *work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks == 0) {
        InputLock_Set(0);
    }
    work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks != FILE_LEAVE_FADE_DELAY_FRAMES)
        return;
    if (work->pendingChoice == MENU_CHOICE_NONE) {
        RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, Menu_ReturnToTitle);
    } else {
        RequestScreenFade(SCREEN_FADE_FROM_WHITE, 0, FileSelect_OnLeaveFaded);
    }
    gMenuWork->callback(MENU_CMD_STOP_MUSIC);
}
