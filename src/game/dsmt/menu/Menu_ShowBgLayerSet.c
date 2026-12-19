#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007LayerSlot.h"

/* Shows (1) or hides (0) a set of the eight BG layers, marking each for
 * upload: 0 sets the full layout, 1 hides layer 1, 2 shows layer 0, 3 hides
 * layers 1-3 and shows 4-7. */
void Menu_ShowBgLayerSet(int sel) {
    Ov007BgLayer **layers = gMenuWork->display->bgLayers;
    Ov007BgLayer *bgLayer;
    switch (sel) {
    case 0:
        bgLayer = layers[0];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[2];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[3];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[LAYER_SLOT_SUB_PLAIN_4];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[LAYER_SLOT_FILE_BACKDROP];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[LAYER_SLOT_MAIN_TEXT];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[LAYER_SLOT_SUB_TEXT];
        bgLayer->visible = bgLayer->dirty = 1;
        break;
    case 1:
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 0;
        break;
    case MENU_BGSET_SHOW_LAYER_0:
        bgLayer = layers[0];
        bgLayer->visible = bgLayer->dirty = 1;
        break;
    case MENU_BGSET_FILE_SELECT:
        bgLayer = layers[2];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[3];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[LAYER_SLOT_SUB_PLAIN_4];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[LAYER_SLOT_FILE_BACKDROP];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[LAYER_SLOT_MAIN_TEXT];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[LAYER_SLOT_SUB_TEXT];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 0;
        break;
    }
}
