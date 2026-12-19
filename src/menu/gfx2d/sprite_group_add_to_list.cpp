#include "menu/gfx2d/sprite_group.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007SpriteGroup::AddToList(Ov007OamList *list) {
    list->Append(root);
}
