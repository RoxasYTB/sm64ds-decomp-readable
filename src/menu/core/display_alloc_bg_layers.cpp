#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu.h"

void MenuDisplay::alloc_bg_layers(int n)
{
    bg_layer_count = n;
    bg_layers = (MenuBgLayer**)menu_mem_alloc_clear(0, n * sizeof(MenuBgLayer*));
}
