#include "Ov007Display.h"
#include "Ov007MenuMem.h"

/* Sizes the sprite-bank table (Work_CreateDisplay asks for 6), zeroed. */
void Display_AllocSpriteBanks(Ov007Display *display, int n) {
    display->spriteBankCount = n;
    display->spriteBanks = MenuMem_AllocClear(0, n * sizeof(Ov007SpriteBank *));
}
