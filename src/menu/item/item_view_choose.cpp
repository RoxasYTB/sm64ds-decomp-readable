#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/menu_item.h"

void Ov007ItemView::choose() {
    int id = item->id;
    if (id == BUTTON_SOUND_PREVIOUS || id == BUTTON_SOUND_NEXT) {
        g_menu_work->item_views[BUTTON_SOUND_MODE]->item->state->requested_state = ITEM_PRESSED;
    } else if (id == BUTTON_SOUND_MODE) {
        g_menu_work->item_views[BUTTON_SOUND_NEXT]->item->state->requested_state = ITEM_PRESSED;
    }
    input_lock_set(0);
    item->state->requested_state = ITEM_PRESSED;
    g_menu_work->chosen_item_id = item->id;
}
