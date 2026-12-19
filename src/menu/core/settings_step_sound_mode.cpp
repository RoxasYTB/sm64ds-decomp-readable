#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

#define SOUND_OPTION_LAST 2

void Settings_StepSoundMode(int step) {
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
