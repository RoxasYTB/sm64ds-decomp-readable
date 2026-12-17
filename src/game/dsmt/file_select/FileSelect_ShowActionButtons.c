#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void FileSelect_ResetSlotChoice(void);

/* FILE_ACTION_BUTTONS: on its first frame clears the slot choice and
 * switches the buttons to BUTTONS_FILE_ACTIONS (FileSelect_ShowFileSlots
 * does the same for BUTTONS_FILE_SLOTS). */
void FileSelect_ShowActionButtons(void) {
    if (gMenuWork->states[STATES_STEP]->stateTicks != 0)
        return;
    FileSelect_ResetSlotChoice();
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_ACTIONS;
}
