#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

void MenuItemNode::refresh_frame()
{
    int next = pick_next_state();
    item->state->requested_state = next;
    item->update_state();
    switch (item->state->current_state) {
        case ITEM_SHOWN:
            update_idle_effects();
            break;
        case ITEM_HIDDEN:
            break;
        case ITEM_PRESSED:
            break;
        case ITEM_SLIDE_IN:
            play_mode_anim();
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
    update_wiggle();
    node->x = item->pos_x;
    node->y = item->pos_y;
    node->visible = item->visible;
    if (node->visible != 0) {
        if (node->y <= -FX32_CONST(100))
            node->visible = 0;
    }
}
