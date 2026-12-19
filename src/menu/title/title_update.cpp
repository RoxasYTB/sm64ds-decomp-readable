#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

void title_update(void)
{
    Ov007Work* work = g_menu_work;
    switch (work->states[STATES_STEP]->current_state) {
        case TITLE_IDLE:
            title_update_idle();
            settings_update_cursor();
            break;
        case TITLE_GROW:
            title_update_grow();
            break;
        case TITLE_WAIT:
            title_update_wait();
            break;
        case TITLE_GROWTH_EASE:
            title_update_growth_ease();
            break;
        case TITLE_ZOOM:
            title_update_zoom();
            break;
        case TITLE_RETURN:
            title_update_return();
            break;
        case TITLE_LEAVE:
            title_update_leave();
            break;
        case TITLE_CHOICE_READY:
            work->choice_ready = 1;
            break;
        case TITLE_SETTINGS:
            title_update_settings();
            settings_update_cursor();
            break;
        case TITLE_SHORT_OPENING:
            title_update_short_opening();
            break;
        case TITLE_OPENING:
            title_update_opening();
            break;
        case TITLE_DIALOG:
            title_update_dialog();
            break;
        default:
            break;
    }
}
