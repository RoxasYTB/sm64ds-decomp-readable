#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

void settings_open(void)
{
    settings_highlight_row(0);
    g_menu_work->settings->boot_args->draw_sound_and_backlight_text();
}
