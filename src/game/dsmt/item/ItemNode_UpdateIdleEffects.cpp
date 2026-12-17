//cpp
#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {

typedef char
    Ov007Work_itemViews_must_be_at_0x114[(int)&((Ov007Work *)0)->itemViews == 0x114 ? 1 : -1];

/* Per-item idle effects, by item id: item 0 bobs its y about the layout'viewItem
 * home row on screen 50-frame sine; item 1 arms screen 60-frame wiggle every 270 frames
 * once the menu is idle; item 7 is visible only while item view 8'viewItem state
 * is 0. */
void ItemNode_UpdateIdleEffects(Ov007ItemNode *self) {
    Ov007Item *item = self->item;
    u16 id = item->id;
    int ticks = item->state->stateTicks;

    switch (id) {
    case 1: {
        Ov007Work *work = gMenuWork;
        short screen = work->states[STATES_SCREEN]->currentState;
        if (screen == SCREEN_TITLE) {
            short step = work->states[STATES_STEP]->currentState;
            if (step == TITLE_IDLE)
                return;
        }
        if (screen == SCREEN_PICKER_SHOW)
            return;
        if (ticks < 40)
            return;
        if (FX_ModS32(ticks - 40, 270) != 0)
            return;
        {
            Ov007Item *wiggling = self->item;
            wiggling->wiggleFrames = 60;
            wiggling->wiggleTimer = wiggling->wiggleFrames;
        }
        return;
    }
    case 0: {
        int phase = FX_ModS32(ticks, 50);
        int angle;
        short sine, base;
        Ov007Item *work;
        phase = ProgressRatio(phase, 50);
        angle = (-phase) * 0xffff;
        angle = ((unsigned)(angle << 4)) >> 0x10;
        sine = FX_SinIdx(angle >> 4);
        work = self->item;
        base = work->layout->homeY;
        work->posY = sine * 3 + (base << 12);
        return;
    }
    case 7: {
        Ov007Work *work = gMenuWork;
        Ov007ItemView *view = work->itemViews[8];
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
}
