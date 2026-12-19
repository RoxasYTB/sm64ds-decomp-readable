#include "Ov007Display.h"
#include "Ov007MenuMem.h"
#include "dsmt/menu.h"

void Ov007Display::AllocSpriteBanks(int n) {
    spriteBankCount = n;
    spriteBanks = (Ov007SpriteBank **)MenuMem_AllocClear(0, n * sizeof(Ov007SpriteBank *));
}
