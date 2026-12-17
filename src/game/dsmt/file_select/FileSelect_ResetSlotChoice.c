#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"
extern void BgLayer_Scroll(struct Ov007BgLayer *layer, int x, int y, u16 tile);

/* Forgets the picked files: the three file buttons (item views 14..16)
 * fade back in, no source or target is picked, both tweens stop with the
 * record board parked off screen, and BG layers 6 and 7 scroll back home. */
void FileSelect_ResetSlotChoice(void) {
    gMenuWork->itemViews[14]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->itemViews[15]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->itemViews[16]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->targetSlot = -1;
    gMenuWork->selectedSlot = gMenuWork->targetSlot;
    gMenuWork->recordBoardAlt = 0;
    gMenuWork->tweenOut[0] = 0x20000;
    gMenuWork->tweenOut[1] = 0x30000;
    gMenuWork->tweens[0]->state = TWEEN_IDLE;
    gMenuWork->tweens[1]->state = TWEEN_IDLE;
    BgLayer_Scroll(gMenuWork->layerSlots[6]->layer, 0, 0, 0);
    BgLayer_Scroll(gMenuWork->layerSlots[7]->layer, 0, 0, 0);
}
