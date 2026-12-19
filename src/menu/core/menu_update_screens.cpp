#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/file_select/file_select.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/item/item_viewer.h"
#include "menu/core/menu.h"
#include "menu/core/menu_message_window.h"
#include "menu/doodle/doodle.h"
#include "menu/title/title_screen.h"

void menu_update_screens(void)
{
    MenuWork* work = g_menu_work;
    MenuMenuState* screen = work->states[STATES_SCREEN];
    MenuMenuState* step = work->states[STATES_STEP];
    int i;

    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        g_menu_work->item_views[i]->item_view_handle_touch(g_menu_work->touch);
    }

    message_window_update();
    menu_state_update(screen);

    if (screen->state_ticks == 0) {
        step->init(0);
        switch (screen->current_state) {
            case SCREEN_TITLE:
                title_enter();
                break;
            case SCREEN_PICKER_SHOW:
                picker_show_enter();
                break;
            case SCREEN_PICKER_DRAW:
                picker_draw_enter();
                break;
            case SCREEN_PICKER_EXIT:
                picker_exit_enter();
                break;
            case SCREEN_FILE_SELECT:
                file_select_enter();
                break;
            case SCREEN_TITLE_RESTART:
                title_restart_enter();
                break;
        }
    }

    menu_state_update(step);

    if (screen->state_ticks == 0 || step->state_ticks == 0) {
        g_menu_work->pad->clear_frame_counts();
    }

    switch (screen->current_state) {
        case SCREEN_TITLE:
            title_update();
            break;
        case SCREEN_PICKER_ENTRY:
            picker_entry_update();
            break;
        case SCREEN_PICKER_SHOW:
            picker_show_update();
            break;
        case SCREEN_PICKER_DRAW:
            picker_draw_update();
            break;
        case SCREEN_PICKER_EXIT:
            picker_exit_update();
            break;
        case SCREEN_FILE_SELECT:
            file_select_update();
            break;
        case SCREEN_TITLE_RESTART:
            title_restart_update();
            break;
    }

    menu_state_update(g_menu_work->states[STATES_BUTTONS]);

    g_menu_work->chosen_item_id = -1;
    for (i = 0; i < MENU_ITEM_VIEW_COUNT; i++) {
        g_menu_work->item_views[i]->refresh_frame();
    }
    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        g_menu_work->item_nodes[i]->refresh_frame();
    }
    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        g_menu_work->layer_slots[i]->refresh_frame();
    }
}
