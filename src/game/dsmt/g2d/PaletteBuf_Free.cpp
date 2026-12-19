#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

#pragma long_calls on

void PaletteBuf_Free(void *block) {
    MenuMem_Free(block);
}
