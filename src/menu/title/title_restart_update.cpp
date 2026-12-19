#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

void TitleRestart_Update(void) {
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
