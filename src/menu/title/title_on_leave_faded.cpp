#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

void Title_OnLeaveFaded(void) {
    Ov007Work *work = gMenuWork;
    int choice = work->pendingChoice;
    if (choice == MENU_CHOICE_FILE_SELECT) {
        work->choiceReady = 0;
        gMenuWork->pendingChoice = 0;
        Menu_OpenFileSelect();
        return;
    }
    if (choice == MENU_CHOICE_REPLAY_OPENING) {
        work->states[STATES_SCREEN]->requestedState = SCREEN_TITLE_RESTART;
    } else {
        work->states[STATES_STEP]->requestedState = TITLE_CHOICE_READY;
    }
}
