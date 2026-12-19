#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"

void Cell_Free(Ov007Cell *cell) {
    MenuMem_Free(cell->oam);
}
