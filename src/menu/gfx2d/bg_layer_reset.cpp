#include "menu/gfx2d/bg_layer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuBgLayer* bg_layer_create(void* screen, int bg, int priority, u16 width, u16 height)
{
    MenuBgLayer* target_layer = (MenuBgLayer*)menu_mem_alloc(0, sizeof(MenuBgLayer));
    target_layer->reset();
    target_layer->screen = screen;
    target_layer->width = width;
    target_layer->height = height;
    target_layer->bg = bg;
    target_layer->priority = priority;
    return target_layer;
}

#pragma long_calls on
void bg_layer_free(void* block)
{
    menu_mem_free(block);
}
#pragma long_calls off

void MenuBgLayer::reset()
{
    fine_scroll_x = fine_scroll_y = 0;
    scroll_x = scroll_y = 0;
    bg = -1;
    visible = 1;
    screen = 0;
    source = 0;
    width = height = 0;
    screen_offset = 0;
    next = prev = 0;
    dirty = 1;
}
