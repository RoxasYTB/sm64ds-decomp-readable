#include "Ov007MenuMem.h"

#pragma long_calls on

void MenuState_Free(void *state) {
    MenuMem_Free(state);
}
