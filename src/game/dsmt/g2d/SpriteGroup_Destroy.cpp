#include "Ov007SpriteGroup.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007SpriteGroup::Destroy() {
    int i;
    for (i = 0; i < *layout; i++) {
        items[i]->Destroy();
    }
    MenuMem_Free(items);
    root->Destroy();
    extra->Destroy();
    MenuMem_Free(this);
}
