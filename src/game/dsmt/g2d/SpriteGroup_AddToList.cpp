#include "Ov007SpriteGroup.h"
#include "dsmt/g2d.h"

void Ov007SpriteGroup::AddToList(Ov007OamList *list) {
    list->Append(root);
}
