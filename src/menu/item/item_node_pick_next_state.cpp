#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"

int Ov007ItemNode::pick_next_state()
{
    Ov007Work* work = g_menu_work;
    Ov007MenuState* mode = work->states[STATES_BUTTONS];
    int mode_ticks = mode->state_ticks;
    Ov007Item* item = this->item;
    int mode_state = mode->current_state;
    Ov007ItemLayout* layout = item->layout;
    int entering = (mode_ticks == 0);
    Ov007MenuState* item_state = item->state;
    int kind = layout->kind;
    int id = item->id;
    int item_current = item_state->current_state;
    int ret = item_state->requested_state;

    switch (mode_state) {
        case BUTTONS_HIDDEN:
            if (entering)
                ret = ITEM_HIDDEN;
            break;
        case BUTTONS_INITIAL:
            if (entering) {
                if (id == ITEM_NODE_BANNER)
                    sprite_set_animation(node, 0, 0, 0, 0);
            }
            break;
        case BUTTONS_TITLE:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
                else if (id == ITEM_NODE_SETTINGS_CURSOR)
                    ret = ITEM_HIDDEN;
            }
            break;
        case BUTTONS_TITLE_LEAVE:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES) {
                    if (id != ITEM_NODE_UNLISTED)
                        ret = ITEM_SLIDE_OUT;
                }
            }
            break;
        case BUTTONS_PICKER_DRAW:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
            }
            break;
        case BUTTONS_PICKER_SHOW:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
            }
            break;
        case BUTTONS_PICKER_ENTRY:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_IN;
            }
            break;
        case BUTTONS_PICKER_6:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT;
            }
            break;
        case BUTTONS_FILE_ACTIONS:
            if (entering) {
                short previous = mode->previous_state;
                int from_title = 1;
                if (previous != BUTTONS_INITIAL && previous != BUTTONS_TITLE)
                    from_title = 0;
                if (kind == ITEM_NODE_KIND_SLIDES) {
                    if (from_title) {
                        if (id != ITEM_NODE_UNLISTED) {
                            ret = ITEM_SHOWN;
                            if (id == ITEM_NODE_BANNER)
                                sprite_set_animation(node, BANNER_ANIM_FILE_ACTIONS, 0, 0, 0);
                        } else
                            ret = ITEM_HIDDEN;
                    } else
                        ret = ITEM_SLIDE_OUT_AND_BACK;
                } else if (kind == ITEM_NODE_KIND_SHOWN) {
                    ret = ITEM_SHOWN;
                    sprite_set_animation(node, 0, 1, 0, 0);
                } else
                    ret = ITEM_HIDDEN;
            }
            break;
        case BUTTONS_FILE_SLOTS:
        case BUTTONS_RECORDS_PICK:
        case BUTTONS_ERASE:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
            }
            break;
        case BUTTONS_RECORDS:
            if (kind == ITEM_NODE_KIND_SLIDES) {
                if (entering)
                    ret = ITEM_SLIDE_OUT;
            }
            break;
        case BUTTONS_COPY:
            if (kind == ITEM_NODE_KIND_SLIDES) {
                if (entering)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
                else {
                    Ov007Work* work2 = g_menu_work;
                    short menu_state = work2->states[STATES_STEP]->current_state;
                    u8 node_anim = work2->item_nodes[ITEM_NODE_BANNER]->node->anim_index;
                    int selected;
                    if (menu_state != FILE_COPY_PICK)
                        break;
                    if (item_current != ITEM_SHOWN)
                        break;
                    selected = work->selected_slot;
                    if ((selected != -1 && node_anim == BANNER_ANIM_COPY_SOURCE)
                        || (selected == -1 && node_anim == BANNER_ANIM_COPY_TARGET))
                        ret = ITEM_SLIDE_OUT_AND_BACK;
                }
            }
            break;
        case BUTTONS_SETTINGS:
            if (entering) {
                if (kind == ITEM_NODE_KIND_SLIDES)
                    ret = ITEM_SLIDE_OUT_AND_BACK;
                else if (id == ITEM_NODE_SETTINGS_CURSOR)
                    ret = ITEM_SHOWN;
            }
            break;
    }
    return ret;
}
