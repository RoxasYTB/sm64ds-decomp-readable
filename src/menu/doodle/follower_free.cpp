#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

#pragma long_calls on

void follower_free(void* block)
{
    menu_mem_free(block);
}
