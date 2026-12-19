#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/file_select.h"

void FileSelect_ShowFileSlots(void) {
    if (gMenuWork->states[STATES_STEP]->stateTicks != 0)
        return;
    FileSelect_ResetSlotChoice();
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_SLOTS;
}
