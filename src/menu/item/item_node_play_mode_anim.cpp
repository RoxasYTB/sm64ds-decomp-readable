#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"

typedef char Ov007WorkSelectedSlotMustBeAt0x58[(int)&((Ov007Work*)0)->selected_slot == 0x58 ? 1 : -1];

void Ov007ItemNode::play_mode_anim()
{
    Ov007Item* item = this->item;
    u16 id = item->id;
    int ticks = item->state->state_ticks;
    Ov007Work* work = g_menu_work;
    short mode = work->states[STATES_BUTTONS]->current_state;

    if (id != ITEM_NODE_BANNER)
        return;
    if (ticks != 0)
        return;

    switch (mode) {
        case BUTTONS_TITLE:
            sprite_set_animation(node, BANNER_ANIM_TITLE, 0, 0, 0);
            break;
        case BUTTONS_SETTINGS:
            sprite_set_animation(node, BANNER_ANIM_SETTINGS, 0, 0, 0);
            break;
        case BUTTONS_PICKER_DRAW:
            sprite_set_animation(node, BANNER_ANIM_PICKER_DRAW, 0, 0, 0);
            break;
        case BUTTONS_PICKER_SHOW:
            sprite_set_animation(node, BANNER_ANIM_PICKER_SHOW, 0, 0, 0);
            break;
        case BUTTONS_PICKER_ENTRY:
            if (work->transition_mode == 1)
                sprite_set_animation(node, BANNER_ANIM_PICKER_SHOW, 0, 0, 0);
            else
                sprite_set_animation(node, BANNER_ANIM_PICKER_DRAW, 0, 0, 0);
            break;
        case BUTTONS_FILE_ACTIONS:
            sprite_set_animation(node, BANNER_ANIM_FILE_ACTIONS, 0, 0, 0);
            break;
        case BUTTONS_FILE_SLOTS:
            sprite_set_animation(node, BANNER_ANIM_FILE_SLOTS, 0, 0, 0);
            break;
        case BUTTONS_RECORDS_PICK:
            sprite_set_animation(node, BANNER_ANIM_RECORDS_PICK, 0, 0, 0);
            break;
        case BUTTONS_COPY:
            if (work->selected_slot == -1)
                sprite_set_animation(node, BANNER_ANIM_COPY_SOURCE, 0, 0, 0);
            else
                sprite_set_animation(node, BANNER_ANIM_COPY_TARGET, 0, 0, 0);
            break;
        case BUTTONS_ERASE:
            sprite_set_animation(node, BANNER_ANIM_ERASE, 0, 0, 0);
            break;
    }
}
