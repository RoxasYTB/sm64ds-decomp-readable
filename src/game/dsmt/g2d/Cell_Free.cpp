#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007Cell::Free() {
    MenuMem_Free(oam);
}
