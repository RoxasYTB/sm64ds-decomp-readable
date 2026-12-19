#include "Ov007Work.h"
#include "dsmt/item_view.h"
#include "dsmt/menu.h"

void Work_CreateItemViews(void) {
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        gMenuWork->itemViews[i] = Ov007ItemView::Create(i);
    }
}
