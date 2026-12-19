#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007LayerSlot.h"
#include "Ov007Transition.h"

extern void FigureScene_Destroy(void);
extern void MenuEffect_RemoveAll(void);
extern void Menu_LoadScreenSet(int i);
extern void Menu_ShowBgLayerSet(int sel);
extern void Menu_SetupScene3D(int scene);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void FileSelect_CountStars(void);
extern void InputLock_Clear(int i);

/* Enter handler of the file select: starts its music, frees the title's
 * figure scene, loads screen set 3 with its layers, lights and fade-in,
 * counts the stars and zeroes the scroll of BG layers 6 and 7. */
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
