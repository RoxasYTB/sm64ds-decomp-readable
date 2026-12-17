#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

/* The file buttons: picks where the button sits for the file select's
 * current step (home, raised, lowered; a picked file stays raised) and
 * slides it there over its slide tween. */
void ItemView_UpdateFileSlot(Ov007ItemView *view) {
    Ov007Item *item;
    Ov007Work *work;
    int slot;
    int x;
    int step;
    int y;
    Ov007Tween *tween;
    int t;

    item = view->item;
    slot = item->id - BUTTON_FILE_A;
    work = gMenuWork;
    step = work->states[STATES_STEP]->currentState;
    x = view->slideToX;
    y = view->slideToY;

    switch (step) {
    case FILE_ACTION_BUTTONS:
        x = item->layout->homeX;
        y = item->layout->homeY;
        break;
    case FILE_SLOTS:
        y = 0x24;
        break;
    case FILE_RECORDS_PICK:
    case FILE_RECORDS_HIDE:
        y = 0x58;
        break;
    case FILE_COPY_PICK:
        if (slot == work->selectedSlot || slot == work->targetSlot)
            y = 0x24;
        else
            y = 0x58;
        break;
    case FILE_ERASE_PICK:
        if (slot == work->selectedSlot)
            y = 0x24;
        else
            y = 0x58;
        break;
    }

    if (item->state->stateWork == 2)
        item->state->stateWork = 0;

    if (x != view->slideToX || y != view->slideToY) {
        view->slideFromX = (short)(item->posX >> 12);
        view->slideFromY = (short)(item->posY >> 12);
        view->slideToX = x;
        view->slideToY = y;
        tween = view->slideTween;
        tween->state = TWEEN_RUNNING;
        tween->mode = TWEEN_STEP;
        tween->t = 0;
        tween->step = 0xa0;
        tween->from = 0;
        *tween->out = tween->from;
        tween->to = 0x1000;
    } else if (view->slideTween->state == TWEEN_DONE) {
        if (item->state->stateWork == 1)
            item->state->stateWork = 2;
    }

    if (view->slideTween->state == TWEEN_DONE)
        return;

    t = view->slideT;
    item->posX = (int)(((s64)(0x1000 - t) * ((int)view->slideFromX << 12) +
                     (s64)t * ((int)view->slideToX << 12)) >>
                    12);
    item->posY = (int)(((s64)(0x1000 - t) * ((int)view->slideFromY << 12) +
                     (s64)t * ((int)view->slideToY << 12)) >>
                    12);
}
