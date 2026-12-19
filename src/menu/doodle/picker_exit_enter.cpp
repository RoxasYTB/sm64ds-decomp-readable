#include "menu/core/transition_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/doodle/doodle.h"
#include "menu/core/menu_screen_fade.h"

void picker_exit_enter(void) {
    input_lock_set(0);
    request_screen_fade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, menu_return_to_title);
}
