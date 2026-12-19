#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Picker.h"
#include "dsmt/input_lock.h"
#include "dsmt/picker.h"
#include "dsmt/picker_scene.h"

void PickerShow_Enter(void) {
    Ov007MenuState *picker = PickerScene_GetMainState();
    picker->requestedState = PICKER_MAIN_FADE_TO_EDIT;
    if (gMenuWork->states[STATES_SCREEN]->previousState != SCREEN_PICKER_ENTRY)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_PICKER_SHOW;
    InputLock_Clear(0);
}
