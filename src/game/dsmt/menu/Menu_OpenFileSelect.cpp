#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/menu.h"

void Menu_OpenFileSelect(void) {
    gMenuWork->pendingBgMode = MENU_BGMODE_FILE_SELECT;
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_FILE_SELECT;
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_ACTIONS;
}
