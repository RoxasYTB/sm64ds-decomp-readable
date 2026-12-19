#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Item.h"

#define ITEM_SLIDE_FRAMES 15
#define ITEM_FADE_FRAMES  20

extern void MenuState_Update(Ov007MenuState *state);
extern int Item_GetStateProgress(Ov007Item *item, int flag, int lo, int hi);
extern void Item_ResetPosition(Ov007Item *item);
extern void Item_SetSlidePosition(Ov007Item *item, int t);

void Item_UpdateState(Ov007Item *item) {
    Ov007MenuState *menuState = item->state;
    int state;
    int ticks;
    int st;
    int flag;

    state = menuState->currentState;
    if ((state == ITEM_SHOWN && menuState->requestedState == ITEM_SLIDE_IN) || (state == ITEM_HIDDEN && menuState->requestedState == ITEM_SLIDE_OUT)) {
        menuState->requestedState = -1;
    } else if (state == ITEM_HIDDEN && menuState->requestedState == ITEM_SLIDE_OUT_AND_BACK) {
        menuState->requestedState = ITEM_SLIDE_IN;
    }

    MenuState_Update(menuState);
    ticks = menuState->stateTicks;
    st = menuState->currentState;
    if (ticks == 0)
        item->wiggleTimer = 0;

    switch (st) {
    case 0:
        if (ticks == 0)
            item->visible = 1;
        break;
    case 1:
        if (ticks == 0) {
            item->fade = FX32_CONST(1.0);
            item->slideOut = 0;
            item->visible = 0;
            Item_ResetPosition(item);
        }
        break;
    case ITEM_PRESSED:
        break;
    case ITEM_SLIDE_IN:
    case ITEM_SLIDE_OUT:
    case ITEM_SLIDE_OUT_AND_BACK:
        flag = st == ITEM_SLIDE_IN;
        if (ticks == 0)
            item->visible = 1;
        item->slideOut = Item_GetStateProgress(item, flag, 0, ITEM_SLIDE_FRAMES);
        {
            int t = item->slideOut;
            Item_SetSlidePosition(item, (int)(((long long)t * t) >> 12));
        }
        if (flag && item->slideOut == 0) {
            item->state->requestedState = 0;
            break;
        }
        if (!flag && item->slideOut == FX32_CONST(1.0)) {
            if (st == ITEM_SLIDE_OUT_AND_BACK)
                item->state->requestedState = ITEM_SLIDE_IN;
            else
                item->state->requestedState = 1;
        }
        break;
    case ITEM_FADE_IN:
    case ITEM_FADE_OUT:
        flag = st == ITEM_FADE_IN;
        if (ticks == 0)
            item->visible = 1;
        if (item->fade == 0)
            item->wiggleTimer = 0;
        if ((flag && item->fade == FX32_CONST(1.0)) || (!flag && item->fade == 0)) {
            item->state->requestedState = 0;
            break;
        }
        item->fade = Item_GetStateProgress(item, flag == 0, 0, ITEM_FADE_FRAMES);
        break;
    }

    if (item->wiggleTimer > 0)
        item->wiggleTimer -= 1;
}
