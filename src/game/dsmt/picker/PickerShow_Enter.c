#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Picker.h"

/* Returns the picker scene's main state (dsmt_picker_scene.cpp). */
extern Ov007MenuState *PickerScene_GetMainState(void);
extern void InputLock_Clear(int i);

/* Entering the picker show screen: sends the picker to its show state and,
 * unless we come from the picker entry screen, shows the show buttons. */
void PickerShow_Enter(void) {
    Ov007MenuState *picker = PickerScene_GetMainState();
    picker->requestedState = PICKER_MAIN_FADE_TO_EDIT;
    if (gMenuWork->states[STATES_SCREEN]->previousState != SCREEN_PICKER_ENTRY)
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_PICKER_SHOW;
    InputLock_Clear(0);
}
