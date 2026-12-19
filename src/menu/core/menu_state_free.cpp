#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

#pragma long_calls on

void menu_state_free(void* state)
{
    menu_mem_free(state);
}
