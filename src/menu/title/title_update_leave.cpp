#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void Title_UpdateLeave(void) {
    Ov007Work *work = gMenuWork;
    if (work->states[STATES_STEP]->stateTicks != 0)
        return;
    {
        int choice = work->pendingChoice;
        if (choice == MENU_CHOICE_REPLAY_OPENING) {
            RequestScreenFade(SCREEN_FADE_FROM_WHITE, 0, Title_OnLeaveFaded);
        } else {
            if (choice == MENU_CHOICE_UNUSED_A || choice == MENU_CHOICE_UNUSED_B) {
                RequestScreenFade(SCREEN_FADE_FROM_BLACK, 0, Title_OnLeaveFaded);
            } else {
                RequestScreenFade(SCREEN_FADE_FROM_WHITE, 0, Title_OnLeaveFaded);
            }
            gMenuWork->callback(MENU_CMD_STOP_MUSIC);
        }
    }
    InputLock_Set(0);
}
