#include "menu/gfx2d/oam_node.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"

void Ov007ItemNode::Destroy() {
    if (item->id == 0)
        node->head->Destroy();
    item->Destroy();
    node->Destroy();
    MenuMem_Free(this);
}
