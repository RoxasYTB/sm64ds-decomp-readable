//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

#define SOUND_OPTION_LAST 2 /* options 0..2, one MENU_CMD_SOUND_OPTION_n each */

/* Steps the settings' sound option by `step` (wrapping over the three),
 * applies it through the scene and redraws the settings text. */
extern "C" void Settings_StepSoundMode(int step) {
    int option = gMenuWork->settings->bootArgs->soundModeItem + step;
    if (option < 0)
        option = SOUND_OPTION_LAST;
    else if (option > SOUND_OPTION_LAST)
        option = 0;
    switch (option) {
    case 0:
        gMenuWork->callback(MENU_CMD_SOUND_OPTION_1);
        break;
    case 1:
        gMenuWork->callback(MENU_CMD_SOUND_OPTION_2);
        break;
    case SOUND_OPTION_LAST:
        gMenuWork->callback(MENU_CMD_SOUND_OPTION_3);
        break;
    }
    gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
}
