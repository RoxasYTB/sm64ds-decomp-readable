#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void MenuDisplay::alloc_sprite_banks(int n)
{
    sprite_bank_count = n;
    sprite_banks = (MenuSpriteBank**)menu_mem_alloc_clear(0, n * sizeof(MenuSpriteBank*));
}
