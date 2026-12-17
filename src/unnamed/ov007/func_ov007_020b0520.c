#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* A screen-fade callback (FileSelect_UpdateLeave, PickerExit_Enter): queues
 * background mode 1 and sends states[0] to state 0. */
void Menu_ReturnToTitle(void) {
    gMenuWork->pendingBgMode = 1;
    gMenuWork->states[0]->requestedState = 0;
}
