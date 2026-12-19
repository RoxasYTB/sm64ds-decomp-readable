#include "menu/core/menu_work.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"

void LayerSlot_UncoverSubScreen(void) {
    Ov007LayerSlot *slot = gMenuWork->layerSlots[LAYER_SLOT_FILE_BACKDROP];
    BgScreen_Fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
    slot->layer->dirty = 1;
    InputLock_Clear(0);
}
