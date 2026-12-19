#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

extern void InputLock_Set(int i);

void ItemView_Choose(Ov007ItemView *view);

/* A button was tapped (ItemView_HandleTouch): it shows pressed, as does its
 * partner (the sound arrows press the sound row, the sound row presses the
 * next arrow), input locks and its id becomes chosenItemId. */
void ItemView_Choose(Ov007ItemView *view) {
    int id = view->item->id;
    if (id == BUTTON_SOUND_PREVIOUS || id == BUTTON_SOUND_NEXT) {
        gMenuWork->itemViews[BUTTON_SOUND_MODE]->item->state->requestedState = ITEM_PRESSED;
    } else if (id == BUTTON_SOUND_MODE) {
        gMenuWork->itemViews[BUTTON_SOUND_NEXT]->item->state->requestedState = ITEM_PRESSED;
    }
    InputLock_Set(0);
    view->item->state->requestedState = ITEM_PRESSED;
    gMenuWork->chosenItemId = view->item->id;
}
