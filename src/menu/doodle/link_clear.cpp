#include "menu/doodle/spring.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

MenuLink* link_create(void)
{
    MenuLink* link = (MenuLink*)menu_mem_alloc(0, sizeof(MenuLink));
    link_clear(link);
    return link;
}

#pragma long_calls on
void link_free(void* block)
{
    menu_mem_free(block);
}
#pragma long_calls off

void link_clear(void* link)
{
    volatile int li = 0;
    MI_CpuFill32(link, li, sizeof(MenuLink));
}
