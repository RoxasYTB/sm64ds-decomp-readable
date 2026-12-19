#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/gfx2d.h"

void MenuSpriteGroup::add_to_list(MenuOamList* list)
{
    list->append(root);
}
