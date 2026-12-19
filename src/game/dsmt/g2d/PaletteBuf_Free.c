#include "Ov007MenuMem.h"

#pragma long_calls on

void PaletteBuf_Free(void *block) {
    MenuMem_Free(block);
}
