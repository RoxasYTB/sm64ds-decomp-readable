#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007LayerSlot.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"
#include "dsmt/menu.h"
#include "dsmt/message_window.h"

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
