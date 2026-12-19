#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Clear(int i);

void Title_OnFadedIn(void) {
    gMenuWork->states[STATES_STEP]->requestedState = TITLE_GROW;
    InputLock_Clear(0);
}
