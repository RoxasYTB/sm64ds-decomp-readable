#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/doodle/picker.h"
#include "menu/core/menu_input_lock.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

void PickerShow_Enter(void) {
    Ov007MenuState *picker = PickerScene_GetMainState();
    picker->requestedState = PICKER_MAIN_FADE_TO_EDIT;
    if (gMenuWork->states[STATES_SCREEN]->previousState != SCREEN_PICKER_ENTRY)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_PICKER_SHOW;
    InputLock_Clear(0);
}
