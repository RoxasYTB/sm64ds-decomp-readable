#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void Title_UpdateIdle(void);
extern void Settings_UpdateCursor(void);
extern void Title_UpdateGrow(void);
extern void Title_UpdateWait(void);
extern int Title_UpdateGrowthEase(void);
extern void Title_UpdateZoom(void);
extern void Title_UpdateReturn(void);
extern void Title_UpdateLeave(void);
extern void Title_UpdateSettings(void);
extern void Title_UpdateShortOpening(void);
extern void Title_UpdateOpening(void);
extern void Title_UpdateDialog(void);

/* Screen 0 (title) update: runs the handler for states[1]'s current state;
 * state 7 just marks the choice ready. */
void Title_Update(void) {
    Ov007Work *w = gMenuWork;
    switch (w->states[1]->currentState) {
    case 0:
        Title_UpdateIdle();
        Settings_UpdateCursor();
        break;
    case 1:
        Title_UpdateGrow();
        break;
    case 2:
        Title_UpdateWait();
        break;
    case 3:
        Title_UpdateGrowthEase();
        break;
    case 4:
        Title_UpdateZoom();
        break;
    case 5:
        Title_UpdateReturn();
        break;
    case 6:
        Title_UpdateLeave();
        break;
    case 7:
        w->choiceReady = 1;
        break;
    case 8:
        Title_UpdateSettings();
        Settings_UpdateCursor();
        break;
    case 10:
        Title_UpdateShortOpening();
        break;
    case 11:
        Title_UpdateOpening();
        break;
    case 9:
        Title_UpdateDialog();
        break;
    default:
        break;
    }
}
