#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"

#pragma long_calls on

void Light_Free(void *block) {
    MenuMem_Free(block);
}
