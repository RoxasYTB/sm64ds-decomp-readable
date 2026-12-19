#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/doodle/picker.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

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
