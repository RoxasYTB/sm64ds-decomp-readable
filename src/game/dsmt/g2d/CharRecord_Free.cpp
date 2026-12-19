#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

#pragma long_calls on

void CharRecord_Free(void *block) {
    MenuMem_Free(block);
}
