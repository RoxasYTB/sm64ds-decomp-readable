#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

#pragma long_calls on

void Follower_Free(void *block) {
    MenuMem_Free(block);
}
