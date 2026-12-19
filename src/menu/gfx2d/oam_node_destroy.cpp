#include "menu/gfx2d/oam_node.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void MenuOamNode::destroy()
{
    if (anim_count) {
        menu_mem_free(anims);
    }
    menu_mem_free(this);
}
