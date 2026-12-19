#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Opens the file select: queues the file select's background mode, clears the pending
 * choice and switches screen and buttons. */
void Menu_OpenFileSelect(void) {
    gMenuWork->pendingBgMode = MENU_BGMODE_FILE_SELECT;
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_FILE_SELECT;
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_ACTIONS;
}
