#include "Ov007Display.h"
#include "Ov007MenuMem.h"
#include "dsmt/menu.h"

void Ov007Display::AllocCharsAndPalettes(int charCount, int paletteCount) {
    characterCount = charCount;
    this->paletteCount = paletteCount;
    characters = (Ov007CharRecord **)MenuMem_AllocClear(0, charCount * sizeof(Ov007CharRecord *));
    palettes = (Ov007Palette **)MenuMem_AllocClear(0, paletteCount * sizeof(Ov007Palette *));
}
