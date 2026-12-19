#include "menu/core/menu_work.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"

void Work_CreateItemViews(void) {
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        gMenuWork->itemViews[i] = Ov007ItemView::Create(i);
    }
}
