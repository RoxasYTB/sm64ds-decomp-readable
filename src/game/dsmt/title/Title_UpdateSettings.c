#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);
extern void Title_ResetPanels(void);
extern void Settings_Open(void);

/* TITLE_SETTINGS: on its first frame brings in the settings buttons and the
 * figure's animation 2 and marks item 9 chosen; on the next, opens the
 * settings panel. */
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
