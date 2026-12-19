#include "menu/core/menu_work.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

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
