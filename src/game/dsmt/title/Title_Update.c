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

/* The title screen's update: runs the handler of its current step;
 * TITLE_CHOICE_READY just hands the choice back to the scene. */
void Title_Update(void) {
    Ov007Work *work = gMenuWork;
    switch (work->states[STATES_STEP]->currentState) {
    case TITLE_IDLE:
        Title_UpdateIdle();
        Settings_UpdateCursor();
        break;
    case TITLE_GROW:
        Title_UpdateGrow();
        break;
    case TITLE_WAIT:
        Title_UpdateWait();
        break;
    case TITLE_GROWTH_EASE:
        Title_UpdateGrowthEase();
        break;
    case TITLE_ZOOM:
        Title_UpdateZoom();
        break;
    case TITLE_RETURN:
        Title_UpdateReturn();
        break;
    case TITLE_LEAVE:
        Title_UpdateLeave();
        break;
    case TITLE_CHOICE_READY:
        work->choiceReady = 1;
        break;
    case TITLE_SETTINGS:
        Title_UpdateSettings();
        Settings_UpdateCursor();
        break;
    case TITLE_SHORT_OPENING:
        Title_UpdateShortOpening();
        break;
    case TITLE_OPENING:
        Title_UpdateOpening();
        break;
    case TITLE_DIALOG:
        Title_UpdateDialog();
        break;
    default:
        break;
    }
}
