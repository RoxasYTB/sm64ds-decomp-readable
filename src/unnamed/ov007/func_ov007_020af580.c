#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Sends states[1] to state 0xc. */
void FileSelect_OnLeaveFaded(void) {
    gMenuWork->states[1]->requestedState = 0xc;
}
