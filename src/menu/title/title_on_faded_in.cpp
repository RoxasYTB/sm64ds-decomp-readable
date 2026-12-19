#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_input_lock.h"
#include "menu/title/title_screen.h"

void title_on_faded_in(void) {
    g_menu_work->states[STATES_STEP]->requested_state = TITLE_GROW;
    input_lock_clear(0);
}
