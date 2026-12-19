#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"
extern void BgLayer_Scroll(struct Ov007BgLayer *layer, int x, int y, u16 tile);

void FileSelect_ResetSlotChoice(void) {
    gMenuWork->itemViews[BUTTON_FILE_A]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->itemViews[BUTTON_FILE_B]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->itemViews[BUTTON_FILE_C]->item->state->requestedState = ITEM_FADE_IN;
    gMenuWork->targetSlot = -1;
    gMenuWork->selectedSlot = gMenuWork->targetSlot;
    gMenuWork->recordBoardAlt = 0;
    gMenuWork->tweenOut[0] = FX32_CONST(32);
    gMenuWork->tweenOut[1] = FX32_CONST(48);
    gMenuWork->tweens[0]->state = TWEEN_IDLE;
    gMenuWork->tweens[1]->state = TWEEN_IDLE;
    BgLayer_Scroll(gMenuWork->layerSlots[LAYER_SLOT_MAIN_TEXT]->layer, 0, 0, 0);
    BgLayer_Scroll(gMenuWork->layerSlots[LAYER_SLOT_SUB_TEXT]->layer, 0, 0, 0);
}
