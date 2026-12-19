#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Tween.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

#define FILE_BUTTON_Y_RAISED 0x24  /* screen y, px, of a file button that is listed or picked */
#define FILE_BUTTON_Y_LOWERED 0x58 /* ... and of one that is not */
#define FILE_SLIDE_STEP 0xa0       /* slide tween step per frame: about 26 frames for 0..0x1000 */
#define FILE_SLIDE_ARRIVED 2       /* stateWork once a slide started (stateWork 1) has finished */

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

    if (x != view->slideToX || y != view->slideToY) {
        view->slideFromX = (short)(item->posX >> 12);
        view->slideFromY = (short)(item->posY >> 12);
        view->slideToX = x;
        view->slideToY = y;
        tween = view->slideTween;
        tween->state = TWEEN_RUNNING;
        tween->mode = TWEEN_STEP;
        tween->t = 0;
        tween->step = FILE_SLIDE_STEP;
        tween->from = 0;
        *tween->out = tween->from;
        tween->to = FX32_CONST(1.0);
    } else if (view->slideTween->state == TWEEN_DONE) {
        if (item->state->stateWork == 1)
            item->state->stateWork = FILE_SLIDE_ARRIVED;
    }

    if (view->slideTween->state == TWEEN_DONE)
        return;

    t = view->slideT;
    item->posX = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)view->slideFromX << 12) +
                     (s64)t * ((int)view->slideToX << 12)) >>
                    12);
    item->posY = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)view->slideFromY << 12) +
                     (s64)t * ((int)view->slideToY << 12)) >>
                    12);
}
