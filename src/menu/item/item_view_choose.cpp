#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/menu_item.h"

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
