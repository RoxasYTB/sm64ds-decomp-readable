#include "Ov007MenuMem.h"

// Frees a scalar tween through the menu free hook.
// Long-branch veneer. #pragma long_calls makes mwccarm emit the pooled
// `ldr ip,[pc]; bx ip` absolute tail-call the ROM uses to reach the target.
#pragma long_calls on

void Tween_Free(void *block) {
    MenuMem_Free(block);
}
