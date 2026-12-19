#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

#define SOUND_OPTION_LAST 2

void settings_step_sound_mode(int step)
{
    int option = g_menu_work->settings->boot_args->sound_mode_item + step;
    if (option < 0)
        option = SOUND_OPTION_LAST;
    else if (option > SOUND_OPTION_LAST)
        option = 0;
    switch (option) {
        case 0:
            g_menu_work->callback(MENU_CMD_SOUND_OPTION_1);
            break;
        case 1:
            g_menu_work->callback(MENU_CMD_SOUND_OPTION_2);
            break;
        case SOUND_OPTION_LAST:
            g_menu_work->callback(MENU_CMD_SOUND_OPTION_3);
            break;
    }
    g_menu_work->settings->boot_args->draw_sound_and_backlight_text();
}
