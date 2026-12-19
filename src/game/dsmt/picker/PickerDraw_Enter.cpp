#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/input_lock.h"
#include "dsmt/picker.h"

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
