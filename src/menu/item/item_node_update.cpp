#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void Ov007ItemNode::Update() {
    int next = PickNextState();
    item->state->requestedState = next;
    item->UpdateState();
    switch (item->state->currentState) {
    case ITEM_SHOWN:
        UpdateIdleEffects();
        break;
    case ITEM_HIDDEN:
        break;
    case ITEM_PRESSED:
        break;
    case ITEM_SLIDE_IN:
        PlayModeAnim();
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
    UpdateWiggle();
    node->x = item->posX;
    node->y = item->posY;
    node->visible = item->visible;
    if (node->visible != 0) {
        if (node->y <= -FX32_CONST(100))
            node->visible = 0;
    }
}
