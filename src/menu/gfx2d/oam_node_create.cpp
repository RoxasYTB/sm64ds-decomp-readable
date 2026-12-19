#include "menu/gfx2d/oam_node.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuOamNode* MenuOamNode::create(int n)
{
    MenuOamNode* node = (MenuOamNode*)menu_mem_alloc(0, sizeof(MenuOamNode));
    if (n == 0) {
        node->anims = 0;
    } else {
        node->anims = (MenuCellAnim**)menu_mem_alloc(0, n * sizeof(MenuCellAnim*));
    }
    node->reset();
    node->anim_count = n;
    sprite_set_animation(node, 0, 1, 0, 0);
    return node;
}
