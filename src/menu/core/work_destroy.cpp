#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/menu_texture.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/item/item_viewer.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"
#include "menu/gfx3d/mesh_stage.h"
#include "menu/doodle/doodle_stage.h"
#include "menu/core/menu_touch_input.h"

void work_destroy(void)
{
    int i;

    if (g_menu_work->states[STATES_SCREEN] != 0) {
        menu_state_free(g_menu_work->states[STATES_SCREEN]);
        g_menu_work->states[STATES_SCREEN] = 0;
    }
    if (g_menu_work->states[STATES_STEP] != 0) {
        menu_state_free(g_menu_work->states[STATES_STEP]);
        g_menu_work->states[STATES_STEP] = 0;
    }
    if (g_menu_work->states[STATES_BUTTONS] != 0) {
        menu_state_free(g_menu_work->states[STATES_BUTTONS]);
        g_menu_work->states[STATES_BUTTONS] = 0;
    }
    if (g_menu_work->cameras[0] != 0) {
        camera_destroy(g_menu_work->cameras[0]);
        g_menu_work->cameras[0] = 0;
    }
    if (g_menu_work->cameras[1] != 0) {
        camera_destroy(g_menu_work->cameras[1]);
        g_menu_work->cameras[1] = 0;
    }
    if (g_menu_work->lights[0] != 0) {
        light_free(g_menu_work->lights[0]);
        g_menu_work->lights[0] = 0;
    }
    if (g_menu_work->lights[1] != 0) {
        light_free(g_menu_work->lights[1]);
        g_menu_work->lights[1] = 0;
    }
    if (g_menu_work->touch != 0) {
        touch_destroy(g_menu_work->touch);
        g_menu_work->touch = 0;
    }
    if (g_menu_work->pad != 0) {
        pad_free(g_menu_work->pad);
        g_menu_work->pad = 0;
    }
    if (g_menu_work->tweens[0] != 0) {
        tween_free(g_menu_work->tweens[0]);
        g_menu_work->tweens[0] = 0;
    }
    if (g_menu_work->tweens[1] != 0) {
        tween_free(g_menu_work->tweens[1]);
        g_menu_work->tweens[1] = 0;
    }
    if (g_menu_work->settings != 0) {
        menu_mem_free(g_menu_work->settings);
        g_menu_work->settings = 0;
    }

    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        if (g_menu_work->textures[i] != 0) {
            g_menu_work->textures[i]->free_record();
            g_menu_work->textures[i] = 0;
        }
    }

    file_cache_release(FILE_SLOT_MENU_TEXTURES);

    if (g_menu_work->palette_state != 0) {
        menu_state_free(g_menu_work->palette_state);
        g_menu_work->palette_state = 0;
    }

    for (i = 0; i < 3; i++) {
        if (g_menu_work->palette_bufs[i] != 0) {
            palette_buf_free(g_menu_work->palette_bufs[i]);
            g_menu_work->palette_bufs[i] = 0;
        }
    }

    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        if (g_menu_work->item_views[i] != 0) {
            g_menu_work->item_views[i]->destroy();
            g_menu_work->item_views[i] = 0;
        }
    }

    work_destroy_display();
    figure_scene_destroy();
    picker_scene_destroy();
    mesh_scene_destroy();

    if (g_menu_work == 0) {
        return;
    }

    menu_mem_free(g_menu_work);
    g_menu_work = 0;
}
