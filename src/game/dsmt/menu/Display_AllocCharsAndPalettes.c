#include "Ov007Display.h"
#include "Ov007MenuMem.h"

void Display_AllocCharsAndPalettes(Ov007Display *display, int charCount, int paletteCount) {
    display->characterCount = charCount;
    display->paletteCount = paletteCount;
    display->characters = MenuMem_AllocClear(0, charCount * sizeof(Ov007CharRecord *));
    display->palettes = MenuMem_AllocClear(0, paletteCount * sizeof(Ov007Palette *));
}
