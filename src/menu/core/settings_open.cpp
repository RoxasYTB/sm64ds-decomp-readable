#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

void Settings_Open(void) {
    Settings_HighlightRow(0);
    gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
}
