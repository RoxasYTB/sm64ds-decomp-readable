#include "Ov007MenuState.h"
#include "Ov007Work.h"

void Menu_ReturnToTitle(void) {
    gMenuWork->pendingBgMode = 1;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
