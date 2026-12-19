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

void FileSelect_Enter(void) {
    Ov007BgLayer **layers;
    Ov007BgLayer *layer;
    gMenuWork->callback(MENU_CMD_PLAY_FILE_SELECT_MUSIC);
    FigureScene_Destroy();
    MenuEffect_RemoveAll();
    Menu_LoadScreenSet(MENU_SET_FILE_SELECT);
    Menu_ShowBgLayerSet(MENU_BGSET_FILE_SELECT);
    Menu_SetupScene3D(SCENE3D_MESH_BACKDROP);
    RequestScreenFade(SCREEN_FADE_FROM_WHITE, SCREEN_FADE_FORWARD, 0);
    FileSelect_CountStars();
    layers = gMenuWork->display->bgLayers;
    layer = layers[LAYER_SLOT_MAIN_TEXT];
    layer->scrollX = 0;
    layer->scrollY = 0;
    layer->fineScrollY = 0;
    layer->fineScrollX = layer->fineScrollY;
    layer = layers[LAYER_SLOT_SUB_TEXT];
    layer->scrollX = 0;
    layer->scrollY = 0;
    layer->fineScrollY = 0;
    layer->fineScrollX = layer->fineScrollY;
    InputLock_Clear(0);
}
