#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Sends states[0] to state 0. */
void TitleRestart_Update(void) {
    gMenuWork->states[0]->requestedState = 0;
}
