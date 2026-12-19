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

void Ov007ItemView::update_file_slot()
{
    Ov007Item* item;
    Ov007Work* work;
    int slot;
    int x;
    int step;
    int y;
    Ov007Tween* tween;
    int t;

    item = this->item;
    slot = item->id - BUTTON_FILE_A;
    work = g_menu_work;
    step = work->states[STATES_STEP]->current_state;
    x = slide_to_x;
    y = slide_to_y;

    switch (step) {
        case FILE_ACTION_BUTTONS:
            x = item->layout->home_x;
            y = item->layout->home_y;
            break;
        case FILE_SLOTS:
            y = FILE_BUTTON_Y_RAISED;
            break;
        case FILE_RECORDS_PICK:
        case FILE_RECORDS_HIDE:
            y = FILE_BUTTON_Y_LOWERED;
            break;
        case FILE_COPY_PICK:
            if (slot == work->selected_slot || slot == work->target_slot)
                y = FILE_BUTTON_Y_RAISED;
            else
                y = FILE_BUTTON_Y_LOWERED;
            break;
        case FILE_ERASE_PICK:
            if (slot == work->selected_slot)
                y = FILE_BUTTON_Y_RAISED;
            else
                y = FILE_BUTTON_Y_LOWERED;
            break;
    }

    if (item->state->state_work == FILE_SLIDE_ARRIVED)
        item->state->state_work = 0;

    if (x != slide_to_x || y != slide_to_y) {
        slide_from_x = (short)(item->pos_x >> 12);
        slide_from_y = (short)(item->pos_y >> 12);
        slide_to_x = x;
        slide_to_y = y;
        tween = slide_tween;
        tween->state = TWEEN_RUNNING;
        tween->mode = TWEEN_STEP;
        tween->t = 0;
        tween->step = FILE_SLIDE_STEP;
        tween->from = 0;
        *tween->out = tween->from;
        tween->to = FX32_CONST(1.0);
    } else if (slide_tween->state == TWEEN_DONE) {
        if (item->state->state_work == 1)
            item->state->state_work = FILE_SLIDE_ARRIVED;
    }

    if (slide_tween->state == TWEEN_DONE)
        return;

    t = slide_t;
    item->pos_x = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)slide_from_x << 12)
                         + (s64)t * ((int)slide_to_x << 12))
                        >> 12);
    item->pos_y = (int)(((s64)(FX32_CONST(1.0) - t) * ((int)slide_from_y << 12)
                         + (s64)t * ((int)slide_to_y << 12))
                        >> 12);
}
