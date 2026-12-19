#include "Ov007MenuMem.h"

#pragma long_calls on

void VecTween_Free(void *block) {
    MenuMem_Free(block);
}
