#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu.h"
#include "menu/title/title_screen.h"

void Title_UpdateSettings(void) {
    Ov007Work *work = gMenuWork;
    int ticks = work->states[STATES_STEP]->stateTicks;
    if (ticks == 0) {
        work->states[STATES_BUTTONS]->requestedState = BUTTONS_SETTINGS;
        Title_StartModelAnim(MENU_MODEL_ANIM_DIALOG, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        gMenuWork->chosenItemId = BUTTON_SOUND_MODE;
        Title_ResetPanels();
    }
    if (ticks == 1) {
        Settings_Open();
    }
}
