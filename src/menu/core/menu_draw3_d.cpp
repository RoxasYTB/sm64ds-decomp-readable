#include "nitro/gx/gx_3d_engine.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_cursor.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/gfx3d/mesh_stage.h"
#include "menu/core/menu_message_window.h"
#include "menu/doodle/doodle_stage.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void menu_draw3_d(void)
{
    MenuMenuState* screen;
    MenuMenuState* step;
    int i;
    int j;
    int draw_model = 1;
    screen = g_menu_work->states[STATES_SCREEN];
    step = g_menu_work->states[STATES_STEP];
    if (screen->current_state != SCREEN_TITLE
        && (screen->current_state != SCREEN_PICKER_ENTRY || step->current_state != 0)) {
        draw_model = 0;
    }
    g_menu_work->palette_bufs[0]->load_toon_table();
    G3X_Reset();
    G3X_ResetMtxStack();
    G3X_SetClearColor(GX_RGB(31, 31, 31), 0, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), true);
    camera_load(1);
    switch (screen->current_state) {
        case 0:
            break;
        case 1:
            if (step->current_state == PICKER_ENTRY_RUN) {
                picker_scene_draw_sprites(g_menu_work->cameras[1]);
            }
            break;
        case SCREEN_PICKER_SHOW:
        case SCREEN_PICKER_DRAW:
        case SCREEN_PICKER_EXIT:
            picker_scene_draw_sprites(g_menu_work->cameras[1]);
            break;
        case SCREEN_FILE_SELECT:
            for (i = BUTTON_FILE_A; i <= BUTTON_FILE_C; i++) {
                s16* total = &g_menu_work->settings->star_counts[i - BUTTON_FILE_A];
                g_menu_work->item_views[i]->draw_number(*total);
            }
            break;
        case SCREEN_TITLE_RESTART:
            break;
    }

    if (draw_model != 0) {
        title_draw_screen_sprites();
    }
    if (message_window_get_kind() != 0) {
        message_window_draw();
    }
    for (j = 0; j < MENU_ITEM_VIEW_COUNT; j++) {
        g_menu_work->item_views[j]->draw_self(g_menu_work->cameras[1]);
    }

    cursor_draw();
    camera_load(0);
    light_update_direction(g_menu_work->lights[0]);
    light_load(g_menu_work->lights[0]);
    switch (screen->current_state) {
        case 0:
            light_update_direction(g_menu_work->lights[1]);
            light_load(g_menu_work->lights[1]);
            break;
        case 1:
            if (step->current_state == PICKER_ENTRY_RUN) {
                picker_scene_update_display();
            }
            break;
        case SCREEN_PICKER_SHOW:
        case SCREEN_PICKER_DRAW:
        case SCREEN_PICKER_EXIT:
            picker_scene_update_display();
            break;
        case SCREEN_FILE_SELECT:
            mesh_scene_draw();
            break;
        case SCREEN_TITLE_RESTART:
            break;
    }

    menu_effect_update_and_draw(&g_menu_work->cameras[0]->view_matrix, 1);
    if (draw_model != 0) {
        title_draw_models();
    }
    screen_fade_draw(g_menu_work->cameras[0]);
}
