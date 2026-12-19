#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_memory.h"

void Ov007Sprite::destroy()
{
    menu_mem_free(frames);
    menu_mem_free(this);
}
