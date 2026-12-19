#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

#define ITEM_SLIDE_FRAMES 15
#define ITEM_FADE_FRAMES  20

void Ov007Item::UpdateState() {
    Ov007MenuState *menuState = state;
    int current;
    int ticks;
    int st;
    int flag;

    current = menuState->currentState;
    if ((current == ITEM_SHOWN && menuState->requestedState == ITEM_SLIDE_IN) || (current == ITEM_HIDDEN && menuState->requestedState == ITEM_SLIDE_OUT)) {
        menuState->requestedState = -1;
    } else if (current == ITEM_HIDDEN && menuState->requestedState == ITEM_SLIDE_OUT_AND_BACK) {
        menuState->requestedState = ITEM_SLIDE_IN;
    }

    MenuState_Update(menuState);
    ticks = menuState->stateTicks;
    st = menuState->currentState;
    if (ticks == 0)
        wiggleTimer = 0;

    switch (st) {
    case 0:
        if (ticks == 0)
            visible = 1;
        break;
    case 1:
        if (ticks == 0) {
            fade = FX32_CONST(1.0);
            slideOut = 0;
            visible = 0;
            ResetPosition();
        }
        break;
    case ITEM_PRESSED:
        break;
    case ITEM_SLIDE_IN:
    case ITEM_SLIDE_OUT:
    case ITEM_SLIDE_OUT_AND_BACK:
        flag = st == ITEM_SLIDE_IN;
        if (ticks == 0)
            visible = 1;
        slideOut = GetStateProgress(flag, 0, ITEM_SLIDE_FRAMES);
        {
            int t = slideOut;
            SetSlidePosition((int)(((long long)t * t) >> 12));
        }
        if (flag && slideOut == 0) {
            state->requestedState = 0;
            break;
        }
        if (!flag && slideOut == FX32_CONST(1.0)) {
            if (st == ITEM_SLIDE_OUT_AND_BACK)
                state->requestedState = ITEM_SLIDE_IN;
            else
                state->requestedState = 1;
        }
        break;
    case ITEM_FADE_IN:
    case ITEM_FADE_OUT:
        flag = st == ITEM_FADE_IN;
        if (ticks == 0)
            visible = 1;
        if (fade == 0)
            wiggleTimer = 0;
        if ((flag && fade == FX32_CONST(1.0)) || (!flag && fade == 0)) {
            state->requestedState = 0;
            break;
        }
        fade = GetStateProgress(flag == 0, 0, ITEM_FADE_FRAMES);
        break;
    }

    if (wiggleTimer > 0)
        wiggleTimer -= 1;
}
