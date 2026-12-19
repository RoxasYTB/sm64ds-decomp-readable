#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_input_lock.h"
#include "menu/title/title_screen.h"

void Title_OnFadedIn(void) {
    gMenuWork->states[STATES_STEP]->requestedState = TITLE_GROW;
    InputLock_Clear(0);
}
