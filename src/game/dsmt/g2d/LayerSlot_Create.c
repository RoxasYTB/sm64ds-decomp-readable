#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007LayerSlot.h"
#include "Ov007MenuMem.h"

extern void *MenuState_Create(int initialState);
extern void *MenuText_GetMainScreen(void);
extern void *MenuText_GetSourceScreen(void);
extern void BgList_Append(Ov007BgList *list, Ov007BgLayer *layer);
extern void *MenuText_GetSubScreen(void);
extern void BgScreen_Fill(void *screen, int rows, unsigned short tile);

/* Builds layer slot `type` around `layer` and links it into the main or sub
 * BG list: 6/7 take prebuilt screen pairs, 1 keeps the loaded screen as its
 * source behind a fresh buffer, 5 starts from a blank (tile 0x300) screen. */
Ov007LayerSlot *LayerSlot_Create(int type, Ov007BgLayer *layer) {
    Ov007LayerSlot *slot = MenuMem_Alloc(0, sizeof(Ov007LayerSlot));
    Ov007Display *display = gMenuWork->display;
    slot->kind = type;
    slot->layer = layer;
    slot->state = MenuState_Create(0);
    switch (type) {
    case LAYER_SLOT_MAIN_TEXT:
        layer->screen = MenuText_GetMainScreen();
        layer->source = MenuText_GetSourceScreen();
        BgList_Append(display->bgListMain, layer);
        break;
    case LAYER_SLOT_SUB_TEXT:
        layer->screen = MenuText_GetSubScreen();
        layer->source = MenuText_GetSourceScreen();
        BgList_Append(display->bgListSub, layer);
        break;
    case LAYER_SLOT_MAIN_FOLLOW:
        layer->source = layer->screen;
        layer->screen = MenuMem_Alloc(0, LAYER_SCREEN_BYTES);
        BgList_Append(display->bgListMain, layer);
        break;
    case LAYER_SLOT_TITLE_SHAKE:
        BgList_Append(display->bgListSub, layer);
        break;
    case LAYER_SLOT_SUB_PLAIN_3:
    case LAYER_SLOT_SUB_PLAIN_4:
        BgList_Append(display->bgListSub, layer);
        break;
    case LAYER_SLOT_FILE_BACKDROP:
        layer->screen = MenuMem_Alloc(0, LAYER_SCREEN_BYTES);
        BgScreen_Fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
        BgList_Append(display->bgListSub, layer);
        break;
    default:
        break;
    }
    return slot;
}
