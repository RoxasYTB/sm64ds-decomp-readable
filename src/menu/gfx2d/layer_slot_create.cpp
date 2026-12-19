#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_message_window.h"

Ov007LayerSlot *Ov007LayerSlot::Create(int type, Ov007BgLayer *layer) {
    Ov007LayerSlot *slot = (Ov007LayerSlot *)MenuMem_Alloc(0, sizeof(Ov007LayerSlot));
    Ov007Display *display = gMenuWork->display;
    slot->kind = type;
    slot->layer = layer;
    slot->state = Ov007MenuState::Create(0);
    switch (type) {
    case LAYER_SLOT_MAIN_TEXT:
        layer->screen = MenuText_GetMainScreen();
        layer->source = MenuText_GetSourceScreen();
        display->bgListMain->Append(layer);
        break;
    case LAYER_SLOT_SUB_TEXT:
        layer->screen = MenuText_GetSubScreen();
        layer->source = MenuText_GetSourceScreen();
        display->bgListSub->Append(layer);
        break;
    case LAYER_SLOT_MAIN_FOLLOW:
        layer->source = layer->screen;
        layer->screen = MenuMem_Alloc(0, LAYER_SCREEN_BYTES);
        display->bgListMain->Append(layer);
        break;
    case LAYER_SLOT_TITLE_SHAKE:
        display->bgListSub->Append(layer);
        break;
    case LAYER_SLOT_SUB_PLAIN_3:
    case LAYER_SLOT_SUB_PLAIN_4:
        display->bgListSub->Append(layer);
        break;
    case LAYER_SLOT_FILE_BACKDROP:
        layer->screen = MenuMem_Alloc(0, LAYER_SCREEN_BYTES);
        BgScreen_Fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
        display->bgListSub->Append(layer);
        break;
    default:
        break;
    }
    return slot;
}
