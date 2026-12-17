#include "Ov007Display.h"
#include "Ov007MenuMem.h"

/* Sizes the character and palette tables (Work_CreateDisplay asks for 4
 * and 6), zeroed. */
void Display_AllocCharsAndPalettes(Ov007Display *display, int a, int b) {
    display->characterCount = a;
    display->paletteCount = b;
    display->characters = MenuMem_AllocClear(0, a * sizeof(Ov007CharRecord *));
    display->palettes = MenuMem_AllocClear(0, b * sizeof(Ov007Palette *));
}
