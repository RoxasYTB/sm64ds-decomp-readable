#include "menu/gfx2d/oam_node.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007OamNode::Destroy() {
    if (animCount) {
        MenuMem_Free(anims);
    }
    MenuMem_Free(this);
}
