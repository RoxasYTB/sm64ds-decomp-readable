#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteGroup::add_to_list(Ov007OamList* list)
{
    list->append(root);
}
