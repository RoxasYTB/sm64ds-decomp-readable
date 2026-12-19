#include "menu/core/menu_work.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/title/title_screen.h"

void title_reset_panels(void)
{
    Ov007Work* work = g_menu_work;
    Ov007BgLayer* main_panel = work->layer_slots[LAYER_SLOT_MAIN_TEXT]->layer;
    Ov007BgLayer* sub_panel = work->layer_slots[LAYER_SLOT_MAIN_FOLLOW]->layer;
    main_panel->scroll_x = 0;
    main_panel->scroll_y = 0;
    main_panel->fine_scroll_y = 0;
    main_panel->fine_scroll_x = main_panel->fine_scroll_y;
    sub_panel->scroll_x = 0;
    sub_panel->scroll_y = 0;
    sub_panel->fine_scroll_y = 0;
    sub_panel->fine_scroll_x = sub_panel->fine_scroll_y;
    main_panel->scroll(0, -DEG(1.0546875), 0);
    sub_panel->scroll(0, -DEG(1.0546875), 0);
}
