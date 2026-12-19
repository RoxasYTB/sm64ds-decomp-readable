#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

extern "C" void Settings_HighlightRow(int mode);

extern "C" void Settings_Open(void) {
    Settings_HighlightRow(0);
    gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
}
