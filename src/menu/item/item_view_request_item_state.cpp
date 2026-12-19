#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void ItemView_RequestItemState(int id, int index, short state) {
    if (id == index)
        return;
    gMenuWork->itemViews[index]->item->state->requestedState = state;
}
