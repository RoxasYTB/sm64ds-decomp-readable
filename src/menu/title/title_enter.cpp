#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu.h"
#include "menu/gfx3d/mesh_stage.h"
#include "menu/doodle/doodle_stage.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void title_enter(void)
{
    switch (g_menu_work->states[STATES_SCREEN]->previous_state) {
        case SCREEN_TITLE_RESTART:
            figure_scene_destroy();
            break;
        case SCREEN_PICKER_EXIT:
            picker_scene_destroy();
            break;
        case SCREEN_FILE_SELECT:
            mesh_scene_destroy();
            g_menu_work->callback(MENU_CMD_PLAY_TITLE_MUSIC);
            break;
        default:
            g_menu_work->settings->minigames_failed = g_menu_work->callback(MENU_CMD_READ_MINIGAME_DATA);
            g_menu_work->settings->files_failed = g_menu_work->callback(MENU_CMD_READ_FILES);
            g_menu_work->settings->dialog_kind = 0;
            break;
    }

    menu_reset_visit();
    menu_load_screen_set(MENU_SET_TITLE);
    menu_show_bg_layer_set(MENU_BGSET_TITLE);

    {
        Ov007Work* work = g_menu_work;
        if ((unsigned short)(short)(work->states[STATES_SCREEN]->previous_state - SCREEN_PICKER_EXIT)
            <= SCREEN_TITLE_RESTART - SCREEN_PICKER_EXIT) {
            work->states[STATES_STEP]->requested_state = TITLE_RETURN;
        } else {
            switch (work->settings->boot_args->status) {
                case BOOT_STATUS_POWER_ON:
                case BOOT_STATUS_RETURNED:
                    work->states[STATES_STEP]->requested_state = TITLE_OPENING;
                    break;
                case BOOT_STATUS_SOFT_RESET:
                    work->states[STATES_STEP]->requested_state = TITLE_SHORT_OPENING;
                    request_screen_fade(
                            SCREEN_FADE_FROM_BLACK_NO_OBJ, SCREEN_FADE_FORWARD | SCREEN_FADE_SUB_ONLY, 0
                    );
                    break;
            }
        }
    }

    g_menu_work->states[STATES_BUTTONS]->requested_state = BUTTONS_HIDDEN;

    g_menu_work->figure_index = g_menu_work->next_figure_index;

    if (g_menu_work->next_figure_index == 0)
        g_menu_work->next_figure_index = 1;
    else
        g_menu_work->next_figure_index = 0;

    menu_setup_scene3_d(SCENE3D_TITLE_FACE);

    g_menu_work->model->visible = 0;
    g_menu_work->figure->model->visible = 0;
    g_menu_work->alt_figure->model->visible = 0;
    title_reset_panels();
}
