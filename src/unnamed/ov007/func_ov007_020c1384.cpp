//cpp
#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"

extern "C" {

/* Frees a cell animation's two tables. */
void func_ov007_020c1384(Ov007CellAnim *anim) {
    MenuMem_Free(anim->frames);
    MenuMem_Free(anim->durations);
}
}
