#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"

void Menu_ReturnToTitle(void) {
    gMenuWork->pendingBgMode = 1;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
