#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "dsmt/input_lock.h"
#include "dsmt/item.h"

void Ov007ItemView::Choose() {
    int id = item->id;
    if (id == BUTTON_SOUND_PREVIOUS || id == BUTTON_SOUND_NEXT) {
        gMenuWork->itemViews[BUTTON_SOUND_MODE]->item->state->requestedState = ITEM_PRESSED;
    } else if (id == BUTTON_SOUND_MODE) {
        gMenuWork->itemViews[BUTTON_SOUND_NEXT]->item->state->requestedState = ITEM_PRESSED;
    }
    InputLock_Set(0);
    item->state->requestedState = ITEM_PRESSED;
    gMenuWork->chosenItemId = item->id;
}
