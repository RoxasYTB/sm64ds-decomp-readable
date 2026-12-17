#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Clear(int i);

/* The screen-fade callback Title_UpdateShortOpening and Title_UpdateReturn
 * install: the figure pops in (TITLE_GROW) and input unlocks. */
void Title_OnFadedIn(void) {
    gMenuWork->states[STATES_STEP]->requestedState = TITLE_GROW;
    InputLock_Clear(0);
}
