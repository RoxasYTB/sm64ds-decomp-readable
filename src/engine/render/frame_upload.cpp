#include "menu/core/menu_work.h"
#include "menu/core/menu.h"

void display_upload(void)
{
    g_menu_work->display->copy_oam_buffers();
    g_menu_work->display->apply_bg_lists();
}
