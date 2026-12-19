#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void Ov007Display::alloc_chars_and_palettes(int char_count, int palette_count)
{
    character_count = char_count;
    this->palette_count = palette_count;
    characters = (Ov007CharRecord**)menu_mem_alloc_clear(0, char_count * sizeof(Ov007CharRecord*));
    palettes = (Ov007Palette**)menu_mem_alloc_clear(0, palette_count * sizeof(Ov007Palette*));
}
