#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007OamNode.h"
#include "Ov007Item.h"

extern int ItemNode_PickNextState(Ov007ItemNode *self);
extern void Item_UpdateState(Ov007Item *item);
extern void ItemNode_UpdateIdleEffects(Ov007ItemNode *self);
extern void ItemNode_PlayModeAnim(Ov007ItemNode *self);
extern void ItemNode_UpdateWiggle(Ov007ItemNode *self);

/* Steps one item node a frame: ItemNode_PickNextState picks the item's next
 * state, Item_UpdateState runs it, states 0 and 3 add their effects, and
 * the node follows the item's position and visibility, hidden once it is
 * at or above y = -0x64 (Q12). */
void ItemNode_Update(Ov007ItemNode *self) {
    int r = ItemNode_PickNextState(self);
    self->item->state->requestedState = r;
    Item_UpdateState(self->item);
    switch (self->item->state->currentState) {
    case 0:
        ItemNode_UpdateIdleEffects(self);
        break;
    case 1:
        break;
    case 2:
        break;
    case 3:
        ItemNode_PlayModeAnim(self);
        break;
    case 4:
        break;
    case 5:
        break;
    case 6:
        break;
    case 7:
        break;
    }
    ItemNode_UpdateWiggle(self);
    self->node->x = self->item->posX;
    self->node->y = self->item->posY;
    self->node->visible = self->item->visible;
    if (self->node->visible != 0) {
        if (self->node->y <= -0x64000)
            self->node->visible = 0;
    }
}
