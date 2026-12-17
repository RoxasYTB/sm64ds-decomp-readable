#include "Ov007MenuMem.h"

/* Frees a state record.
 * The state object pointer is forwarded in r0 to the installed free callback.
 * Keep the long-call veneer: retail uses an absolute pooled tail branch. */
#pragma long_calls on

void MenuState_Free(void *state) {
    MenuMem_Free(state);
}
