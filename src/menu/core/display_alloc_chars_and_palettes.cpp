#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void Ov007Display::AllocCharsAndPalettes(int charCount, int paletteCount) {
    characterCount = charCount;
    this->paletteCount = paletteCount;
    characters = (Ov007CharRecord **)MenuMem_AllocClear(0, charCount * sizeof(Ov007CharRecord *));
    palettes = (Ov007Palette **)MenuMem_AllocClear(0, paletteCount * sizeof(Ov007Palette *));
}
