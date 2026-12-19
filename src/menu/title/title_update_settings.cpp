#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

void title_update_settings(void)
{
    Ov007Work* work = g_menu_work;
    int ticks = work->states[STATES_STEP]->state_ticks;
    if (ticks == 0) {
        work->states[STATES_BUTTONS]->requested_state = BUTTONS_SETTINGS;
        title_start_model_anim(MENU_MODEL_ANIM_DIALOG, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        g_menu_work->chosen_item_id = BUTTON_SOUND_MODE;
        title_reset_panels();
    }
    if (ticks == 1) {
        settings_open();
    }
}
