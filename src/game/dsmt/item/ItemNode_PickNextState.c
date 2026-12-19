#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007OamNode.h"
#include "Ov007Item.h"

extern void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame);

/* The state an item node asks for this frame: on the first frame of a new
 * button layout, by the node's layout kind and id; otherwise it keeps its
 * request. */
int ItemNode_PickNextState(Ov007ItemNode *self) {
    Ov007Work *work = gMenuWork;
    Ov007MenuState *mode = work->states[STATES_BUTTONS];
    int modeTicks = mode->stateTicks;
    Ov007Item *item = self->item;
    int modeState = mode->currentState;
    Ov007ItemLayout *layout = item->layout;
    int entering = (modeTicks == 0);
    Ov007MenuState *itemState = item->state;
    int kind = layout->kind;
    int id = item->id;
    int itemCurrent = itemState->currentState;
    int ret = itemState->requestedState;

    switch (modeState) {
    case BUTTONS_HIDDEN:
        if (entering)
            ret = ITEM_HIDDEN;
        break;
    case BUTTONS_INITIAL:
        if (entering) {
            if (id == ITEM_NODE_BANNER)
                Sprite_SetAnimation(self->node, 0, 0, 0, 0);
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
            short previous = mode->previousState;
            int fromTitle = (previous == BUTTONS_INITIAL || previous == BUTTONS_TITLE);
            if (kind == ITEM_NODE_KIND_SLIDES) {
                if (fromTitle) {
                    if (id != ITEM_NODE_UNLISTED) {
                        ret = ITEM_SHOWN;
                        if (id == ITEM_NODE_BANNER)
                            Sprite_SetAnimation(self->node, BANNER_ANIM_FILE_ACTIONS, 0, 0, 0);
                    } else
                        ret = ITEM_HIDDEN;
                } else
                    ret = ITEM_SLIDE_OUT_AND_BACK;
            } else if (kind == ITEM_NODE_KIND_SHOWN) {
                ret = ITEM_SHOWN;
                Sprite_SetAnimation(self->node, 0, 1, 0, 0);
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
                /* the ROM reloads the work pointer here */
                Ov007Work *work2 = gMenuWork;
                short menuState = work2->states[STATES_STEP]->currentState;
                u8 nodeAnim = work2->itemNodes[ITEM_NODE_BANNER]->node->animIndex;
                int selected;
                if (menuState != FILE_COPY_PICK)
                    break;
                if (itemCurrent != ITEM_SHOWN)
                    break;
                selected = work->selectedSlot;
                if ((selected != -1 && nodeAnim == BANNER_ANIM_COPY_SOURCE) || (selected == -1 && nodeAnim == BANNER_ANIM_COPY_TARGET))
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
