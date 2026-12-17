#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
extern void Settings_HighlightRow(int mode);
extern Ov007MenuState *Cursor_GetState(void);

/* Once item view 8 is idle, hands chosenItemId to the cursor (items 10/11 as
 * 9) and moves the settings highlight: items 9-11 the sound-mode row, 12/13
 * the backlight row, 8 next to item view 8. */
void Settings_UpdateCursor(void)
{
    Ov007Work *work = gMenuWork;
    if (work->itemViews[8]->item->state->currentState != 0)
        return;
    switch (work->chosenItemId) {
    case 9: case 10: case 11: Settings_HighlightRow(0); break;
    case 12: case 13: Settings_HighlightRow(1); break;
    case 8: Settings_HighlightRow(3); break;
    }
    {
        int val = gMenuWork->chosenItemId;
        if (val == -1) return;
        /* Cursor_GetState returns the menu cursor's state
         * (Cursor_Update's Ov007Cursor::state) */
        if ((unsigned int)(val - 0xa) <= 1) {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = 9;
        } else {
            Ov007MenuState *menuState = Cursor_GetState();
            menuState->requestedState = val;
        }
    }
}
