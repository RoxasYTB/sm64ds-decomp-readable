#include "Ov007MenuMem.h"

// Frees a vector tween (the camera's eye and target tweens).
// Long-branch veneer. #pragma long_calls makes mwccarm emit the pooled
// `ldr ip,[pc]; bx ip` absolute tail-call the ROM uses to reach the target.
#pragma long_calls on

void VecTween_Free(void *block) {
    MenuMem_Free(block);
}
