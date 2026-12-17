#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void Menu_OpenFileSelect(void);

/* The screen-fade callback Title_UpdateLeave installs: the main button
 * opens the file select, an idle timeout replays the opening, any other
 * choice goes back to the scene. */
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
