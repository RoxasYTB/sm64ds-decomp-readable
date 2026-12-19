#include "menu/core/menu_work.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"

void menu_reset_visit(void)
{
    input_lock_set(0);
    g_menu_work->pending_capture = 0;
    g_menu_work->pending_bg_mode = 1;
    g_menu_work->pending_choice = MENU_CHOICE_NONE;
    g_menu_work->choice_ready = 0;
    g_menu_work->frameCount = 0;
    g_menu_work->chosen_item_id = -1;
    g_menu_work->camera_preset = 0;
    g_menu_work->transition_mode = 1;
    camera_frame_item_views();
    int i;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        g_menu_work->item_views[i]->reset_sprite(g_menu_work->cameras[1]);
    }
}
