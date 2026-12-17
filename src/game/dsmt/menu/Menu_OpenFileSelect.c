#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Opens the file select: queues background mode 6, clears the pending
 * choice and switches screen and buttons. */
void Menu_OpenFileSelect(void) {
    gMenuWork->pendingBgMode = 6;
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_FILE_SELECT;
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_ACTIONS;
}
