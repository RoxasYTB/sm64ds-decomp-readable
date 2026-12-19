#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/doodle/picker.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

#define PICKER_ENTRY_BUTTONS_FRAME 40

typedef char Ov007WorkTransitionModeMustBeAt0x20[(int)&((Ov007Work*)0)->transition_mode == 0x20 ? 1 : -1];

void picker_entry_update(void)
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* menu_state = work->states[STATES_STEP];
    int state = menu_state->current_state;
    int ticks = menu_state->state_ticks;

    switch (state) {
        case PICKER_ENTRY_CAPTURE:
            if (ticks == 0) {
                work->pending_capture = 1;
                input_lock_set(0);
                return;
            }
            if (ticks != 1)
                return;
            work->pending_bg_mode = MENU_BGMODE_PICKER_CAPTURE;
            menu_show_bg_layer_set(MENU_BGSET_HIDE_LAYER_1);
            g_menu_work->states[STATES_STEP]->requested_state = PICKER_ENTRY_LOAD;
            return;
        case PICKER_ENTRY_LOAD:
            if (ticks == 0) {
                menu_load_screen_set(MENU_SET_PICKER);
                return;
            }
            if (ticks != 1)
                return;
            work->pending_bg_mode = MENU_BGMODE_PICKER_BG0_TOP;
            menu_show_bg_layer_set(MENU_BGSET_SHOW_LAYER_0);
            g_menu_work->states[STATES_STEP]->requested_state = PICKER_ENTRY_RUN;
            return;
        case PICKER_ENTRY_RUN: {
            int leaving = 0;
            int transition_mode;
            if (ticks == 0) {
                figure_scene_destroy();
                menu_effect_remove_all();
                menu_setup_scene3_d(SCENE3D_PICKER);
            }
            if (ticks == PICKER_ENTRY_BUTTONS_FRAME) {
                g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_PICKER_ENTRY;
            }
            transition_mode = g_menu_work->transition_mode;
            switch (transition_mode) {
                case 1:
                    if (picker_scene_get_display_state()->current_state == PICKER_DISPLAY_IDLE) {
                        g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_PICKER_SHOW;
                        leaving = 1;
                    }
                    break;
                case 0:
                    if (picker_scene_get_display_state()->current_state == PICKER_DISPLAY_SHOW) {
                        g_menu_work->states[STATES_SCREEN]->requested_state = SCREEN_PICKER_DRAW;
                        leaving = 1;
                    }
                    break;
            }
            if (leaving) {
                g_menu_work->pending_bg_mode = MENU_BGMODE_PICKER_LEAVE;
            }
            return;
        }
    }
}
