#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Ov007Display::apply_bg_lists() {
    bg_list_main->apply();
    bg_list_sub->apply();
}
