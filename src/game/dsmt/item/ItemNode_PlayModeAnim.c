#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007OamNode.h"
#include "Ov007Item.h"
extern void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev, int frame);

typedef char
    Ov007Work_selectedSlot_must_be_at_0x58[(int)&((Ov007Work *)0)->selectedSlot == 0x58 ? 1 : -1];

/* While an item node slides in: on the first frame, node 1 (the banner)
 * shows the animation that matches the current button layout. */
void ItemNode_PlayModeAnim(Ov007ItemNode *icon) {
    Ov007Item *item = icon->item;
    u16 id = item->id;
    int ticks = item->state->stateTicks;
    Ov007Work *work = gMenuWork;
    short mode = work->states[STATES_BUTTONS]->currentState;

    if (id != 1)
        return;
    if (ticks != 0)
        return;

    switch (mode) {
    case BUTTONS_TITLE:
        Sprite_SetAnimation(icon->node, 0, 0, 0, 0);
        break;
    case BUTTONS_SETTINGS:
        Sprite_SetAnimation(icon->node, 3, 0, 0, 0);
        break;
    case 4:
        Sprite_SetAnimation(icon->node, 2, 0, 0, 0);
        break;
    case BUTTONS_PICKER_SHOW:
        Sprite_SetAnimation(icon->node, 1, 0, 0, 0);
        break;
    case BUTTONS_PICKER_ENTRY:
        if (work->transitionMode == 1)
            Sprite_SetAnimation(icon->node, 1, 0, 0, 0);
        else
            Sprite_SetAnimation(icon->node, 2, 0, 0, 0);
        break;
    case BUTTONS_FILE_ACTIONS:
        Sprite_SetAnimation(icon->node, 4, 0, 0, 0);
        break;
    case BUTTONS_FILE_SLOTS:
        Sprite_SetAnimation(icon->node, 5, 0, 0, 0);
        break;
    case BUTTONS_RECORDS_PICK:
        Sprite_SetAnimation(icon->node, 6, 0, 0, 0);
        break;
    case BUTTONS_COPY:
        if (work->selectedSlot == -1)
            Sprite_SetAnimation(icon->node, 7, 0, 0, 0);
        else
            Sprite_SetAnimation(icon->node, 8, 0, 0, 0);
        break;
    case BUTTONS_ERASE:
        Sprite_SetAnimation(icon->node, 9, 0, 0, 0);
        break;
    }
}
