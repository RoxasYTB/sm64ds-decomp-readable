#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void Ov007Display::AllocSpriteBanks(int n) {
    spriteBankCount = n;
    spriteBanks = (Ov007SpriteBank **)MenuMem_AllocClear(0, n * sizeof(Ov007SpriteBank *));
}
