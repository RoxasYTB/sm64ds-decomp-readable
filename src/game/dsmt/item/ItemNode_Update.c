#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007OamNode.h"
#include "Ov007Item.h"

extern int ItemNode_PickNextState(Ov007ItemNode *self);
extern void Item_UpdateState(Ov007Item *item);
extern void ItemNode_UpdateIdleEffects(Ov007ItemNode *self);
extern void ItemNode_PlayModeAnim(Ov007ItemNode *icon);
extern void ItemNode_UpdateWiggle(Ov007ItemNode *self);

/* Steps one item node a frame: ItemNode_PickNextState picks the item's next
 * state, Item_UpdateState runs it, shown items run their idle effects, sliding-in ones their animation, and
 * the node follows the item's position and visibility, hidden once it is
 * at or above y = -0x64 (Q12). */
void ItemNode_Update(Ov007ItemNode *self) {
    int next = ItemNode_PickNextState(self);
    self->item->state->requestedState = next;
    Item_UpdateState(self->item);
    switch (self->item->state->currentState) {
    case ITEM_SHOWN:
        ItemNode_UpdateIdleEffects(self);
        break;
    case ITEM_HIDDEN:
        break;
    case ITEM_PRESSED:
        break;
    case ITEM_SLIDE_IN:
        ItemNode_PlayModeAnim(self);
        break;
    case ITEM_SLIDE_OUT:
        break;
    case ITEM_FADE_IN:
        break;
    case ITEM_FADE_OUT:
        break;
    case ITEM_SLIDE_OUT_AND_BACK:
        break;
    }
    ItemNode_UpdateWiggle(self);
    self->node->x = self->item->posX;
    self->node->y = self->item->posY;
    self->node->visible = self->item->visible;
    if (self->node->visible != 0) {
        if (self->node->y <= -FX32_CONST(100))
            self->node->visible = 0;
    }
}
