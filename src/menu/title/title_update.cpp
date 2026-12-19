#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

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
