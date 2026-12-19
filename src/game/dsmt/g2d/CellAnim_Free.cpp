#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007CellAnim::Free() {
    MenuMem_Free(frames);
    MenuMem_Free(durations);
}
