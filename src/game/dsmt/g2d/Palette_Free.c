#include "Ov007MenuMem.h"

// Long-branch veneer. #pragma long_calls makes mwccarm emit the pooled
// `ldr ip,[pc]; bx ip` absolute tail-call the ROM uses to reach the target.
#pragma long_calls on

/* Frees a palette record (Palette_Create's). */
void Palette_Free(void *block) {
    MenuMem_Free(block);
}
