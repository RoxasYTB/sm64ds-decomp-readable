#include "Ov007Work.h"
#include "Ov007BgLayer.h"
#include "Ov007LayerSlot.h"

extern void BgLayer_Scroll(Ov007BgLayer *layer, int x, int y, u16 tile);

/* Resets the scroll of layer slots 6 and 1 and rebuilds both screens from
 * their sources at a y offset of -0xc0 pixels (BgLayer_Scroll). */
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
    BgLayer_Scroll(mainPanel, 0, -DEG(1.0546875), 0);
    BgLayer_Scroll(subPanel, 0, -DEG(1.0546875), 0);
}
