#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void MenuDisplay::alloc_chars_and_palettes(int char_count, int palette_count)
{
    character_count = char_count;
    this->palette_count = palette_count;
    characters = (MenuCharRecord**)menu_mem_alloc_clear(0, char_count * sizeof(MenuCharRecord*));
    palettes = (MenuPalette**)menu_mem_alloc_clear(0, palette_count * sizeof(MenuPalette*));
}
