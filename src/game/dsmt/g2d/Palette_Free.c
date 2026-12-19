#include "Ov007MenuMem.h"

#pragma long_calls on

void Palette_Free(void *block) {
    MenuMem_Free(block);
}
