#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void work_create(void)
{
    g_menu_work = (MenuWork*)menu_mem_alloc(g_work_heap_name, sizeof(MenuWork));
    work_create_systems();
    work_create_textures();
    work_create_palettes();
    work_create_item_views();
    work_create_display();
    g_menu_work->pad_184 = 0;
}
