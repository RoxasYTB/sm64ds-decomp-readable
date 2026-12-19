#include "Ov007MenuMem.h"
#include "dsmt/math.h"

#pragma long_calls on

void VecTween_Free(void *block) {
    MenuMem_Free(block);
}
