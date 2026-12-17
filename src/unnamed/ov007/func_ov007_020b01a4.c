#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void FileSelect_ResetSlotChoice(void);

/* On the first tick of states[1]'s state: FileSelect_ResetSlotChoice, then
 * states[2] to state 9. FileSelect_ShowActionButtons is the same with state 8. */
void FileSelect_ShowFileSlots(void) {
    if (gMenuWork->states[1]->stateTicks != 0)
        return;
    FileSelect_ResetSlotChoice();
    gMenuWork->states[2]->requestedState = 9;
}
