#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void FileSelect_ResetSlotChoice(void);

/* On the first tick of states[1]'s state: FileSelect_ResetSlotChoice, then
 * states[2] to state 8. FileSelect_ShowFileSlots is the same with state 9. */
void FileSelect_ShowActionButtons(void) {
    if (gMenuWork->states[1]->stateTicks != 0)
        return;
    FileSelect_ResetSlotChoice();
    gMenuWork->states[2]->requestedState = 8;
}
