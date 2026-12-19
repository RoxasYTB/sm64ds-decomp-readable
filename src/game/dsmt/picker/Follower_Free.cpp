#include "Ov007MenuMem.h"
#include "dsmt/picker.h"

#pragma long_calls on

void Follower_Free(void *block) {
    MenuMem_Free(block);
}
