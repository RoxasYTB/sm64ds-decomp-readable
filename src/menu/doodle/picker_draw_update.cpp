#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/doodle/picker.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

void picker_draw_update(void)
{
    Ov007MenuState* menu_state = g_menu_work->states[STATES_STEP];
    int state = menu_state->current_state;
    int ticks = menu_state->state_ticks;
    Ov007MenuState* picker;

    switch (state) {
        case 0:
            if (ticks == 0) {
                picker = picker_scene_get_main_state();
                picker->requested_state = PICKER_MAIN_INTRO;
            }
            picker = picker_scene_get_main_state();
            if (picker->current_state == PICKER_MAIN_DRAW)
                g_menu_work->states[STATES_STEP]->requested_state = 1;
            break;
        case 1:
            if (ticks == 0) {
                picker = picker_scene_get_main_state();
                picker->requested_state = PICKER_MAIN_DRAW;
                input_lock_clear(0);
            }
            picker = picker_scene_get_main_state();
            if (picker->current_state == PICKER_MAIN_DRAWN)
                g_menu_work->item_views[BUTTON_PICKER_SHOW]->item->state->requested_state = ITEM_PRESSED;
            break;
    }
    picker_scene_update();
}
