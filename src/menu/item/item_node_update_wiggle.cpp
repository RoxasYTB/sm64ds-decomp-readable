#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_state.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_work.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/item/menu_item.h"

#define BANNER_WIGGLE_DEGREES_PER_FRAME 45

void Ov007ItemNode::UpdateWiggle() {
    Ov007Item *item = this->item;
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
