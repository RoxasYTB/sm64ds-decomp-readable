#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_message_window.h"

Ov007LayerSlot* Ov007LayerSlot::create(int type, Ov007BgLayer* layer)
{
    Ov007LayerSlot* slot = (Ov007LayerSlot*)menu_mem_alloc(0, sizeof(Ov007LayerSlot));
    Ov007Display* display = g_menu_work->display;
    slot->kind = type;
    slot->layer = layer;
    slot->state = Ov007MenuState::create(0);
    switch (type) {
        case LAYER_SLOT_MAIN_TEXT:
            layer->screen = menu_text_get_main_screen();
            layer->source = menu_text_get_source_screen();
            display->bg_list_main->append(layer);
            break;
        case LAYER_SLOT_SUB_TEXT:
            layer->screen = menu_text_get_sub_screen();
            layer->source = menu_text_get_source_screen();
            display->bg_list_sub->append(layer);
            break;
        case LAYER_SLOT_MAIN_FOLLOW:
            layer->source = layer->screen;
            layer->screen = menu_mem_alloc(0, LAYER_SCREEN_BYTES);
            display->bg_list_main->append(layer);
            break;
        case LAYER_SLOT_TITLE_SHAKE:
            display->bg_list_sub->append(layer);
            break;
        case LAYER_SLOT_SUB_PLAIN_3:
        case LAYER_SLOT_SUB_PLAIN_4:
            display->bg_list_sub->append(layer);
            break;
        case LAYER_SLOT_FILE_BACKDROP:
            layer->screen = menu_mem_alloc(0, LAYER_SCREEN_BYTES);
            bg_screen_fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
            display->bg_list_sub->append(layer);
            break;
        default:
            break;
    }
    return slot;
}
