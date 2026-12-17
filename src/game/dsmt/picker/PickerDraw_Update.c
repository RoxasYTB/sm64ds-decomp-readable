#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

/* Returns the picker scene's states[0] (unit020b8f50). */
extern Ov007MenuState *PickerScene_GetMainState(void);
extern void InputLock_Clear(int i);
extern void PickerScene_Update(void);

/* Screen 3 update: steps the picker alongside states[1]: in state 0 it starts the picker
 * (state 1) and leaves once the picker reaches state 2; in state 1 it moves
 * the picker to state 2 and, once the picker reaches state 3, sends item view
 * 3's item to state 2. Then PickerScene_Update. */
void PickerDraw_Update(void) {
    Ov007MenuState *menuState = gMenuWork->states[STATES_STEP];
    int state = menuState->currentState;
    int ticks = menuState->stateTicks;
    Ov007MenuState *picker;

    switch (state) {
    case 0:
        if (ticks == 0) {
            picker = PickerScene_GetMainState();
            picker->requestedState = 1;
        }
        picker = PickerScene_GetMainState();
        if (picker->currentState == 2)
            gMenuWork->states[STATES_STEP]->requestedState = 1;
        break;
    case 1:
        if (ticks == 0) {
            picker = PickerScene_GetMainState();
            picker->requestedState = 2;
            InputLock_Clear(0);
        }
        picker = PickerScene_GetMainState();
        if (picker->currentState == 3)
            gMenuWork->itemViews[3]->item->state->requestedState = 2;
        break;
    }
    PickerScene_Update();
}
