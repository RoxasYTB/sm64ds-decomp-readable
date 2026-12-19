#include "menu/core/menu_work.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/title/title_screen.h"

void Title_ResetPanels(void) {
    Ov007Work *work = gMenuWork;
    Ov007BgLayer *mainPanel = work->layerSlots[LAYER_SLOT_MAIN_TEXT]->layer;
    Ov007BgLayer *subPanel = work->layerSlots[LAYER_SLOT_MAIN_FOLLOW]->layer;
    mainPanel->scrollX = 0;
    mainPanel->scrollY = 0;
    mainPanel->fineScrollY = 0;
    mainPanel->fineScrollX = mainPanel->fineScrollY;
    subPanel->scrollX = 0;
    subPanel->scrollY = 0;
    subPanel->fineScrollY = 0;
    subPanel->fineScrollX = subPanel->fineScrollY;
    mainPanel->Scroll(0, -DEG(1.0546875), 0);
    subPanel->Scroll(0, -DEG(1.0546875), 0);
}
