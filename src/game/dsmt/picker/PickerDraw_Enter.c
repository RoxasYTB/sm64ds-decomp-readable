#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);

/* Enter handler of screen 3 (picker drawing): sends states[2] to state 4
 * unless it is in state 7 with no transition
 * mode, then sets states[1]'s current state to 1 when states[0] came from
 * state 1, to 0 otherwise. */
void PickerDraw_Enter(void) {
    Ov007Work *work = gMenuWork;
    Ov007MenuState *menuState = work->states[STATES_BUTTONS];

    if (menuState->currentState != 7 || work->transitionMode != 0)
        menuState->requestedState = 4;

    work = gMenuWork;
    if (work->states[STATES_SCREEN]->previousState != 1)
        work->states[STATES_STEP]->currentState = 0;
    else
        work->states[STATES_STEP]->currentState = 1;

    InputLock_Set(0);
}
