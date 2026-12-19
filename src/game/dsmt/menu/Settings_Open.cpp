#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "dsmt/menu.h"

void Settings_Open(void) {
    Settings_HighlightRow(0);
    gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
}
