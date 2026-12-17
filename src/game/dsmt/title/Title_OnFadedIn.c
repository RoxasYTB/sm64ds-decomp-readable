#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Clear(int i);

/* The screen-fade callback Title_UpdateShortOpening and Title_UpdateReturn
 * install: sends states[1] to state 1 (the model grows in) and unlocks input. */
void Title_OnFadedIn(void) {
    gMenuWork->states[1]->requestedState = 1;
    InputLock_Clear(0);
}
