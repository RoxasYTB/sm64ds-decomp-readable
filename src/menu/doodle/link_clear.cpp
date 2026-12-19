#include "menu/doodle/spring.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Link *link_create(void) {
    Ov007Link *link = (Ov007Link *)menu_mem_alloc(0, sizeof(Ov007Link));
    link_clear(link);
    return link;
}

#pragma long_calls on
void link_free(void *block) {
    menu_mem_free(block);
}
#pragma long_calls off

void link_clear(void *link) {
    volatile int li = 0;
    MI_CpuFill32(link, li, sizeof(Ov007Link));
}
