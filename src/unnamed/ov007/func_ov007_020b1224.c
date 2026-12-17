#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
extern void Settings_HighlightRow(int x);
extern Ov007MenuState *Cursor_GetState(void);

void Settings_UpdateCursor(void)
{
    Ov007Work *w = gMenuWork;
    if (w->itemViews[8]->item->state->currentState != 0)
        return;
    switch (w->chosenItemId) {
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
            Ov007MenuState *p = Cursor_GetState();
            p->requestedState = 9;
        } else {
            Ov007MenuState *p = Cursor_GetState();
            p->requestedState = val;
        }
    }
}
