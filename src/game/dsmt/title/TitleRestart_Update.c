#include "Ov007MenuState.h"
#include "Ov007Work.h"

void TitleRestart_Update(void) {
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
