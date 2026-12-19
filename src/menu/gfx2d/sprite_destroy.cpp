#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_memory.h"

void Ov007Sprite::Destroy() {
    MenuMem_Free(frames);
    MenuMem_Free(this);
}
