#include "Ov007Sprite.h"
#include "Ov007MenuMem.h"

void Sprite_Destroy(Ov007Sprite *sprite) {
    MenuMem_Free(sprite->frames);
    MenuMem_Free(sprite);
}
