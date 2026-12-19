#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_cursor.h"
#include "menu/core/menu.h"

void settings_update_cursor(void)
{
    Ov007Work* work = g_menu_work;
    if (work->item_views[BUTTON_SETTINGS_OK]->item->state->current_state != 0)
        return;
    switch (work->chosen_item_id) {
        case BUTTON_SOUND_MODE:
        case BUTTON_SOUND_PREVIOUS:
        case BUTTON_SOUND_NEXT:
            settings_highlight_row(SETTINGS_ROW_SOUND);
            break;
        case BUTTON_BACKLIGHT_ON:
        case BUTTON_BACKLIGHT_OFF:
            settings_highlight_row(SETTINGS_ROW_BACKLIGHT);
            break;
        case BUTTON_SETTINGS_OK:
            settings_highlight_row(SETTINGS_ROW_OK);
            break;
    }
    {
        int val = g_menu_work->chosen_item_id;
        if (val == -1)
            return;

        if ((unsigned int)(val - BUTTON_SOUND_PREVIOUS) <= 1) {
            Ov007MenuState* menu_state = cursor_get_state();
            menu_state->requested_state = BUTTON_SOUND_MODE;
        } else {
            Ov007MenuState* menu_state = cursor_get_state();
            menu_state->requested_state = val;
        }
    }
}
