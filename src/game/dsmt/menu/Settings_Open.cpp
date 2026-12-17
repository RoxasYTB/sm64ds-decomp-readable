//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

extern "C" void Settings_HighlightRow(int mode);

/* Title_UpdateSettings's second tick: Settings_HighlightRow in mode 0, then
 * the file-select header redrawn from the boot arguments
 * (DrawSoundAndBacklightText). */
extern "C" void Settings_Open(void) {
    Settings_HighlightRow(0);
    gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
}
