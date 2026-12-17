#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Returns the picker scene's states[0] (unit020b8f50). */
extern Ov007MenuState *PickerScene_GetMainState(void);
extern void InputLock_Clear(int i);

/* Enter handler of screen 2 (picker edit): sends the picker's states[0] to
 * state 5, and states[2] too unless
 * states[0] came from state 1. */
void PickerShow_Enter(void) {
    Ov007MenuState *picker = PickerScene_GetMainState();
    picker->requestedState = 5;
    if (gMenuWork->states[STATES_SCREEN]->previousState != 1)
        gMenuWork->states[STATES_BUTTONS]->requestedState = 5;
    InputLock_Clear(0);
}
