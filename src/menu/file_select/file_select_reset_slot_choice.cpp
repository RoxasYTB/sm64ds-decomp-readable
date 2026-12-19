#include "menu/core/menu_state.h"
#include "menu/util/tween.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx2d/gfx2d.h"

void file_select_reset_slot_choice(void)
{
    g_menu_work->item_views[BUTTON_FILE_A]->item->state->requested_state = ITEM_FADE_IN;
    g_menu_work->item_views[BUTTON_FILE_B]->item->state->requested_state = ITEM_FADE_IN;
    g_menu_work->item_views[BUTTON_FILE_C]->item->state->requested_state = ITEM_FADE_IN;
    g_menu_work->target_slot = -1;
    g_menu_work->selected_slot = g_menu_work->target_slot;
    g_menu_work->record_board_alt = 0;
    g_menu_work->tween_out[0] = FX32_CONST(32);
    g_menu_work->tween_out[1] = FX32_CONST(48);
    g_menu_work->tweens[0]->state = TWEEN_IDLE;
    g_menu_work->tweens[1]->state = TWEEN_IDLE;
    g_menu_work->layer_slots[LAYER_SLOT_MAIN_TEXT]->layer->scroll(0, 0, 0);
    g_menu_work->layer_slots[LAYER_SLOT_SUB_TEXT]->layer->scroll(0, 0, 0);
}
