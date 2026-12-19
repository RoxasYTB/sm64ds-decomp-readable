#include "Ov007Work.h"
#include "dsmt/g2d.h"
#include "dsmt/item.h"
#include "dsmt/menu.h"

void Work_DestroyDisplay(void) {
    int i;
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        gMenuWork->itemNodes[i]->Destroy();
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        gMenuWork->layerSlots[i]->Destroy();
    }
    gMenuWork->display->Destroy();
}
