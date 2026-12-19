#include "Ov007Work.h"

extern struct Ov007ItemView *ItemView_Create(int i);

void Work_CreateItemViews(void) {
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        gMenuWork->itemViews[i] = ItemView_Create(i);
    }
}
