#include "Ov007Work.h"
#include "Ov007BgLayer.h"
#include "Ov007LayerSlot.h"

extern void BgScreen_Fill(void *screen, int rows, unsigned short tile);
extern void InputLock_Clear(int i);

/* Blanks layer slot 5's screen to tile 0x300 (0x18 rows) and marks it for
 * upload. */
void LayerSlot_UncoverSubScreen(void) {
    Ov007LayerSlot *slot = gMenuWork->layerSlots[LAYER_SLOT_FILE_BACKDROP];
    BgScreen_Fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
    slot->layer->dirty = 1;
    InputLock_Clear(0);
}
