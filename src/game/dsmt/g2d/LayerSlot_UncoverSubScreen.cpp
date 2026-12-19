#include "Ov007Work.h"
#include "Ov007BgLayer.h"
#include "Ov007LayerSlot.h"
#include "dsmt/g2d.h"
#include "dsmt/input_lock.h"

void LayerSlot_UncoverSubScreen(void) {
    Ov007LayerSlot *slot = gMenuWork->layerSlots[LAYER_SLOT_FILE_BACKDROP];
    BgScreen_Fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
    slot->layer->dirty = 1;
    InputLock_Clear(0);
}
