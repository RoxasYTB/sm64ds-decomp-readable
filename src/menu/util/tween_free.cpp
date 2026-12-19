#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

#pragma long_calls on

void tween_free(void* block)
{
    menu_mem_free(block);
}
