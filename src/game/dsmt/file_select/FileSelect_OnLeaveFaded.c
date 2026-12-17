#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* The fade callback of FILE_LEAVE: the choice goes back to the scene. */
void FileSelect_OnLeaveFaded(void) {
    gMenuWork->states[STATES_STEP]->requestedState = FILE_CHOICE_READY;
}
