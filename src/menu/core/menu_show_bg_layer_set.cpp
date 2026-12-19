#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu.h"

void menu_show_bg_layer_set(int sel)
{
    Ov007BgLayer** layers = g_menu_work->display->bg_layers;
    Ov007BgLayer* bg_layer;
    switch (sel) {
        case 0:
            bg_layer = layers[0];
            bg_layer->visible = bg_layer->dirty = 0;
            bg_layer = layers[1];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[2];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[3];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[LAYER_SLOT_SUB_PLAIN_4];
            bg_layer->visible = bg_layer->dirty = 0;
            bg_layer = layers[LAYER_SLOT_FILE_BACKDROP];
            bg_layer->visible = bg_layer->dirty = 0;
            bg_layer = layers[LAYER_SLOT_MAIN_TEXT];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[LAYER_SLOT_SUB_TEXT];
            bg_layer->visible = bg_layer->dirty = 1;
            break;
        case 1:
            bg_layer = layers[1];
            bg_layer->visible = bg_layer->dirty = 0;
            break;
        case MENU_BGSET_SHOW_LAYER_0:
            bg_layer = layers[0];
            bg_layer->visible = bg_layer->dirty = 1;
            break;
        case MENU_BGSET_FILE_SELECT:
            bg_layer = layers[2];
            bg_layer->visible = bg_layer->dirty = 0;
            bg_layer = layers[3];
            bg_layer->visible = bg_layer->dirty = 0;
            bg_layer = layers[LAYER_SLOT_SUB_PLAIN_4];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[LAYER_SLOT_FILE_BACKDROP];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[LAYER_SLOT_MAIN_TEXT];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[LAYER_SLOT_SUB_TEXT];
            bg_layer->visible = bg_layer->dirty = 1;
            bg_layer = layers[1];
            bg_layer->visible = bg_layer->dirty = 0;
            break;
    }
}
