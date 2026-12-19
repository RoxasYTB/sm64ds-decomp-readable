#include "Ov007Display.h"
#include "Ov007MenuMem.h"

void Display_AllocSpriteBanks(Ov007Display *display, int n) {
    display->spriteBankCount = n;
    display->spriteBanks = MenuMem_AllocClear(0, n * sizeof(Ov007SpriteBank *));
}
