#include "Ov007Item.h"
#include "Ov007MenuMem.h"

extern void MenuState_Free(void *state);

/* Frees an item: its menu state, then the record. */
void Item_Destroy(Ov007Item *item) {
    MenuState_Free(item->state);
    MenuMem_Free(item);
}
