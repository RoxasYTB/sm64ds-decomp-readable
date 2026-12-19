#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

#pragma long_calls on

void MenuState_Free(void *state) {
    MenuMem_Free(state);
}
