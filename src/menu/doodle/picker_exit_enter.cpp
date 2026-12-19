#include "menu/core/transition_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/doodle/doodle.h"
#include "menu/core/menu_screen_fade.h"

void PickerExit_Enter(void) {
    InputLock_Set(0);
    RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, Menu_ReturnToTitle);
}
