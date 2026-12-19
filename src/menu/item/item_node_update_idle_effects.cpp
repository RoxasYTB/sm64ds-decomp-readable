#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/item/menu_item.h"

#define BANNER_WIGGLE_FIRST_TICK 40
#define BANNER_WIGGLE_PERIOD 270
#define WIGGLE_FRAMES 60
#define BOBBER_PERIOD_FRAMES 50
#define BOBBER_PIXELS 3

typedef char
    Ov007Work_itemViews_must_be_at_0x114[(int)&((Ov007Work *)0)->itemViews == 0x114 ? 1 : -1];

void Ov007ItemNode::UpdateIdleEffects() {
    Ov007Item *item = this->item;
    u16 id = item->id;
    int ticks = item->state->stateTicks;

    switch (id) {
    case ITEM_NODE_BANNER: {
        Ov007Work *work = gMenuWork;
        short screen = work->states[STATES_SCREEN]->currentState;
        if (screen == SCREEN_TITLE) {
            short step = work->states[STATES_STEP]->currentState;
            if (step == TITLE_IDLE)
                return;
        }
        if (screen == SCREEN_PICKER_SHOW)
            return;
        if (ticks < BANNER_WIGGLE_FIRST_TICK)
            return;
        if (FX_ModS32(ticks - BANNER_WIGGLE_FIRST_TICK, BANNER_WIGGLE_PERIOD) != 0)
            return;
        {
            Ov007Item *wiggling = this->item;
            wiggling->wiggleFrames = WIGGLE_FRAMES;
            wiggling->wiggleTimer = wiggling->wiggleFrames;
        }
        return;
    }
    case ITEM_NODE_BOBBER: {
        int phase = FX_ModS32(ticks, BOBBER_PERIOD_FRAMES);
        int angle;
        short sine, base;
        Ov007Item *work;
        phase = ProgressRatio(phase, BOBBER_PERIOD_FRAMES);
        angle = (-phase) * ANGLE_TURN_MAX;
        angle = ((unsigned)(angle << 4)) >> 0x10;
        sine = FX_SinIdx(angle >> 4);
        work = this->item;
        base = work->layout->homeY;
        work->posY = sine * BOBBER_PIXELS + (base << 12);
        return;
    }
    case ITEM_NODE_SETTINGS_CURSOR: {
        Ov007Work *work = gMenuWork;
        Ov007ItemView *view = work->itemViews[BUTTON_SETTINGS_OK];
        Ov007Item *viewItem = view->item;
        short viewState = viewItem->state->currentState;
        if (viewState == ITEM_SHOWN) {
            if (item->visible == 0)
                item->visible = 1;
        } else {
            if (item->visible != 0)
                item->visible = 0;
        }
        return;
    }
    }
}
