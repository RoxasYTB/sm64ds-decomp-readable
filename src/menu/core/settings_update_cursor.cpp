#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_cursor.h"
#include "menu/core/menu.h"

void Settings_UpdateCursor(void)
{
    Ov007Work *work = gMenuWork;
    if (work->itemViews[BUTTON_SETTINGS_OK]->item->state->currentState != 0)
        return;
    switch (work->chosenItemId) {
    case BUTTON_SOUND_MODE: case BUTTON_SOUND_PREVIOUS: case BUTTON_SOUND_NEXT: Settings_HighlightRow(SETTINGS_ROW_SOUND); break;
    case BUTTON_BACKLIGHT_ON: case BUTTON_BACKLIGHT_OFF: Settings_HighlightRow(SETTINGS_ROW_BACKLIGHT); break;
    case BUTTON_SETTINGS_OK: Settings_HighlightRow(SETTINGS_ROW_OK); break;
    }
    {
        int val = gMenuWork->chosenItemId;
        if (val == -1) return;

        if ((unsigned int)(val - BUTTON_SOUND_PREVIOUS) <= 1) {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = BUTTON_SOUND_MODE;
        } else {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = val;
        }
    }
}
