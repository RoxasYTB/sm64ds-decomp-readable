#include "menu/core/menu_work.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"

void layer_slot_uncover_sub_screen(void) {
    Ov007LayerSlot *slot = g_menu_work->layer_slots[LAYER_SLOT_FILE_BACKDROP];
    bg_screen_fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
    slot->layer->dirty = 1;
    input_lock_clear(0);
}
