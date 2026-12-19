#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Picker.h"
#include "Ov007Item.h"

/* Returns the picker scene's main state (dsmt_picker_scene.cpp). */
extern Ov007MenuState *PickerScene_GetMainState(void);
extern void InputLock_Clear(int i);
extern void PickerScene_Update(void);

/* Updates the picker draw screen, stepping the picker scene with it: the first
 * step starts the picker (its state 1) and moves on once the picker reaches
 * state 2; the second moves the picker to state 2 and, once it reaches
 * state 3, presses the show button. Then PickerScene_Update. */
void PickerDraw_Update(void) {
    Ov007MenuState *menuState = gMenuWork->states[STATES_STEP];
    int state = menuState->currentState;
    int ticks = menuState->stateTicks;
    Ov007MenuState *picker;

    switch (state) {
    case 0:
        if (ticks == 0) {
            picker = PickerScene_GetMainState();
            picker->requestedState = PICKER_MAIN_INTRO;
        }
        picker = PickerScene_GetMainState();
        if (picker->currentState == PICKER_MAIN_DRAW)
            gMenuWork->states[STATES_STEP]->requestedState = 1;
        break;
    case 1:
        if (ticks == 0) {
            picker = PickerScene_GetMainState();
            picker->requestedState = PICKER_MAIN_DRAW;
            InputLock_Clear(0);
        }
        picker = PickerScene_GetMainState();
        if (picker->currentState == PICKER_MAIN_DRAWN)
            gMenuWork->itemViews[BUTTON_PICKER_SHOW]->item->state->requestedState = ITEM_PRESSED;
        break;
    }
    PickerScene_Update();
}
