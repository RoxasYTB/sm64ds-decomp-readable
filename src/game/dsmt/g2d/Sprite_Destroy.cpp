#include "Ov007Sprite.h"
#include "Ov007MenuMem.h"

void Ov007Sprite::Destroy() {
    MenuMem_Free(frames);
    MenuMem_Free(this);
}
