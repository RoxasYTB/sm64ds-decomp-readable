//cpp
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" {

/* Item 1'item wiggle: while its state is idle and wiggleTimer runs, posY swings
 * about the layout'item home row on remaining sine that fades out with the remaining
 * time. */
void ItemNode_UpdateWiggle(Ov007ItemNode *self) {
    Ov007Item *item = self->item;
    if (item->id != 1)
        return;
    if (item->state->currentState != ITEM_SHOWN)
        return;
    int remaining = item->wiggleTimer;
    if (remaining > 0) {
        int frames = item->wiggleFrames;
        int elapsed = frames - remaining;
        int progress;
        progress = ProgressRatio(elapsed, frames);
        int angle = ((progress * (item->wiggleFrames * 45)) >> 0xc) << 0x10;
        int degrees = FX_DivS32(angle, 360);
        int sine = FX_SinIdx((u16)degrees >> 4);
        int fade = 0x1000 - progress;
        int swing = FX_MUL(sine, fade);
        int homeY = item->layout->homeY;
        item->posY = (homeY << 0xc) + (swing << 2);
    } else {
        int homeY = item->layout->homeY;
        item->posY = homeY << 0xc;
    }
}
}
