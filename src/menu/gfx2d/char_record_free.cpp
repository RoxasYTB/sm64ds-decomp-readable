#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

#pragma long_calls on

void char_record_free(void *block) {
    menu_mem_free(block);
}
