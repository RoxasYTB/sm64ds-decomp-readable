#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "Ov007Settings.h"
extern void Settings_HighlightRow(int mode);
extern Ov007MenuState *Cursor_GetState(void);

/* Once item view 8 is idle, hands chosenItemId to the cursor (items 10/11 as
 * 9) and moves the settings highlight: items 9-11 the sound-mode row, 12/13
 * the backlight row, 8 next to item view 8. */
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
        /* Cursor_GetState returns the menu cursor's state
         * (Cursor_Update's Ov007Cursor::state) */
        if ((unsigned int)(val - BUTTON_SOUND_PREVIOUS) <= 1) {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = BUTTON_SOUND_MODE;
        } else {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = val;
        }
    }
}
