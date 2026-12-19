#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu.h"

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
