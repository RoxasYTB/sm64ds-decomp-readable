#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

#define ITEM_SLIDE_FRAMES 15
#define ITEM_FADE_FRAMES  20

void Ov007Item::update_state()
{
    Ov007MenuState* menu_state = state;
    int current;
    int ticks;
    int st;
    int flag;

    current = menu_state->current_state;
    if ((current == ITEM_SHOWN && menu_state->requested_state == ITEM_SLIDE_IN)
        || (current == ITEM_HIDDEN && menu_state->requested_state == ITEM_SLIDE_OUT)) {
        menu_state->requested_state = -1;
    } else if (current == ITEM_HIDDEN && menu_state->requested_state == ITEM_SLIDE_OUT_AND_BACK) {
        menu_state->requested_state = ITEM_SLIDE_IN;
    }

    menu_state_update(menu_state);
    ticks = menu_state->state_ticks;
    st = menu_state->current_state;
    if (ticks == 0)
        wiggle_timer = 0;

    switch (st) {
        case 0:
            if (ticks == 0)
                visible = 1;
            break;
        case 1:
            if (ticks == 0) {
                fade = FX32_CONST(1.0);
                slide_out = 0;
                visible = 0;
                reset_position();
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
            slide_out = get_state_progress(flag, 0, ITEM_SLIDE_FRAMES);
            {
                int t = slide_out;
                set_slide_position((int)(((long long)t * t) >> 12));
            }
            if (flag && slide_out == 0) {
                state->requested_state = 0;
                break;
            }
            if (!flag && slide_out == FX32_CONST(1.0)) {
                if (st == ITEM_SLIDE_OUT_AND_BACK)
                    state->requested_state = ITEM_SLIDE_IN;
                else
                    state->requested_state = 1;
            }
            break;
        case ITEM_FADE_IN:
        case ITEM_FADE_OUT:
            flag = st == ITEM_FADE_IN;
            if (ticks == 0)
                visible = 1;
            if (fade == 0)
                wiggle_timer = 0;
            if ((flag && fade == FX32_CONST(1.0)) || (!flag && fade == 0)) {
                state->requested_state = 0;
                break;
            }
            fade = get_state_progress(flag == 0, 0, ITEM_FADE_FRAMES);
            break;
    }

    if (wiggle_timer > 0)
        wiggle_timer -= 1;
}
