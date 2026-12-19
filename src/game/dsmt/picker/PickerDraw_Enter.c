#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void InputLock_Set(int i);

/* Entering the picker draw screen: switches the buttons to layout 4 unless
 * the picker entry buttons are up with no transition mode, then starts at
 * step 1 when we come from the picker entry screen, at step 0 otherwise. */
void PickerDraw_Enter(void) {
    Ov007Work *work = gMenuWork;
    Ov007MenuState *menuState = work->states[STATES_BUTTONS];

    if (menuState->currentState != BUTTONS_PICKER_ENTRY || work->transitionMode != 0)
        menuState->requestedState = BUTTONS_PICKER_DRAW;

    work = gMenuWork;
    if (work->states[STATES_SCREEN]->previousState != SCREEN_PICKER_ENTRY)
        work->states[STATES_STEP]->currentState = 0;
    else
        work->states[STATES_STEP]->currentState = 1;

    InputLock_Set(0);
}
