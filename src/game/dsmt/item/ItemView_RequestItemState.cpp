#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "dsmt/item.h"

void ItemView_RequestItemState(int id, int index, short state) {
    if (id == index)
        return;
    gMenuWork->itemViews[index]->item->state->requestedState = state;
}
