#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/transition_state.h"
#include "menu/core/figure_stage.h"
#include "menu/file_select/file_select.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/core/menu_screen_fade.h"

void file_select_enter(void) {
    Ov007BgLayer **layers;
    Ov007BgLayer *layer;
    g_menu_work->callback(MENU_CMD_PLAY_FILE_SELECT_MUSIC);
    figure_scene_destroy();
    menu_effect_remove_all();
    menu_load_screen_set(MENU_SET_FILE_SELECT);
    menu_show_bg_layer_set(MENU_BGSET_FILE_SELECT);
    menu_setup_scene3_d(SCENE3D_MESH_BACKDROP);
    request_screen_fade(SCREEN_FADE_FROM_WHITE, SCREEN_FADE_FORWARD, 0);
    file_select_count_stars();
    layers = g_menu_work->display->bg_layers;
    layer = layers[LAYER_SLOT_MAIN_TEXT];
    layer->scroll_x = 0;
    layer->scroll_y = 0;
    layer->fine_scroll_y = 0;
    layer->fine_scroll_x = layer->fine_scroll_y;
    layer = layers[LAYER_SLOT_SUB_TEXT];
    layer->scroll_x = 0;
    layer->scroll_y = 0;
    layer->fine_scroll_y = 0;
    layer->fine_scroll_x = layer->fine_scroll_y;
    input_lock_clear(0);
}
