#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/util/tween.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/item/menu_item.h"

#define FILE_BUTTON_Y_RAISED 0x24
#define FILE_BUTTON_Y_LOWERED 0x58
#define FILE_SLIDE_STEP 0xa0
#define FILE_SLIDE_ARRIVED 2

void Ov007ItemView::UpdateFileSlot() {
    Ov007Item *item;
    Ov007Work *work;
    int slot;
    int x;
    int step;
    int y;
    Ov007Tween *tween;
    int t;

    item = this->item;
    slot = item->id - BUTTON_FILE_A;
    work = gMenuWork;
    step = work->states[STATES_STEP]->currentState;
    x = slideToX;
    y = slideToY;

    switch (step) {
    case FILE_ACTION_BUTTONS:
        x = item->layout->homeX;
        y = item->layout->homeY;
        break;
    case FILE_SLOTS:
        y = FILE_BUTTON_Y_RAISED;
        break;
    case FILE_RECORDS_PICK:
    case FILE_RECORDS_HIDE:
        y = FILE_BUTTON_Y_LOWERED;
        break;
    case FILE_COPY_PICK:
        if (slot == work->selectedSlot || slot == work->targetSlot)
            y = FILE_BUTTON_Y_RAISED;
        else
            y = FILE_BUTTON_Y_LOWERED;
        break;
    case FILE_ERASE_PICK:
        if (slot == work->selectedSlot)
            y = FILE_BUTTON_Y_RAISED;
        else
            y = FILE_BUTTON_Y_LOWERED;
        break;
    }

    if (item->state->stateWork == FILE_SLIDE_ARRIVED)
        item->state->stateWork = 0;

    if (x != slideToX || y != slideToY) {
        slideFromX = (short)(item->posX >> 12);
        slideFromY = (short)(item->posY >> 12);
        slideToX = x;
        slideToY = y;
        tween = slideTween;
        tween->state = TWEEN_RUNNING;
        tween->mode = TWEEN_STEP;
        tween->t = 0;
        tween->step = FILE_SLIDE_STEP;
        tween->from = 0;
        *tween->out = tween->from;
        tween->to = FX32_CONST(1.0);
    } else if (slideTween->state == TWEEN_DONE) {
        if (item->state->stateWork == 1)
            item->state->stateWork = FILE_SLIDE_ARRIVED;
    }

    if (slideTween->state == TWEEN_DONE)
        return;

    t = slideT;
    item->posX = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)slideFromX << 12) +
                     (s64)t * ((int)slideToX << 12)) >>
                    12);
    item->posY = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)slideFromY << 12) +
                     (s64)t * ((int)slideToY << 12)) >>
                    12);
}
