#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/input_lock.h"
#include "dsmt/title.h"

void Title_OnFadedIn(void) {
    gMenuWork->states[STATES_STEP]->requestedState = TITLE_GROW;
    InputLock_Clear(0);
}
