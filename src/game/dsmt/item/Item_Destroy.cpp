#include "Ov007Item.h"
#include "Ov007MenuMem.h"
#include "dsmt/item.h"
#include "dsmt/menu.h"

void Ov007Item::Destroy() {
    MenuState_Free(state);
    MenuMem_Free(this);
}
