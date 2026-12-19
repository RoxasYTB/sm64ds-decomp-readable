#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007LayerSlot.h"
#include "Ov007Transition.h"
#include "dsmt/figure_scene.h"
#include "dsmt/file_select.h"
#include "dsmt/input_lock.h"
#include "dsmt/menu.h"
#include "dsmt/menu_effect.h"
#include "dsmt/screen_fade.h"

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
