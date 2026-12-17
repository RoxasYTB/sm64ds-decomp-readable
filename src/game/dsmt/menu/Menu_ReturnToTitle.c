#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* A screen-fade callback (FileSelect_UpdateLeave, PickerExit_Enter): queues
 * background mode 1 and goes back to the title screen. */
void Menu_ReturnToTitle(void) {
    gMenuWork->pendingBgMode = 1;
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
