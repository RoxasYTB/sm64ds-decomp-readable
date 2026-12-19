//cpp
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Item.h"
#include "Ov007Work.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {

#define BANNER_WIGGLE_DEGREES_PER_FRAME 45 /* sine phase advanced per frame of the wiggle */

/* Item 1'item wiggle: while its state is idle and wiggleTimer runs, posY swings
 * about the layout'item home row on remaining sine that fades out with the remaining
 * time. */
void ItemNode_UpdateWiggle(Ov007ItemNode *self) {
    Ov007Item *item = self->item;
    if (item->id != ITEM_NODE_BANNER)
        return;
    if (item->state->currentState != ITEM_SHOWN)
        return;
    int remaining = item->wiggleTimer;
    if (remaining > 0) {
        int frames = item->wiggleFrames;
        int elapsed = frames - remaining;
        int progress;
        progress = ProgressRatio(elapsed, frames);
        int angle = ((progress * (item->wiggleFrames * BANNER_WIGGLE_DEGREES_PER_FRAME)) >> 0xc) << 0x10;
        int degrees = FX_DivS32(angle, DEGREES_PER_TURN);
        int sine = FX_SinIdx((u16)degrees >> 4);
        int fade = FX32_CONST(1.0) - progress;
        int swing = FX_MUL(sine, fade);
        int homeY = item->layout->homeY;
        item->posY = (homeY << 0xc) + (swing << 2);
    } else {
        int homeY = item->layout->homeY;
        item->posY = homeY << 0xc;
    }
}
}
