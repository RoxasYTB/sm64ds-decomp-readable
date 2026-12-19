#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"

void FileSelect_ShowActionButtons(void) {
    if (gMenuWork->states[STATES_STEP]->stateTicks != 0)
        return;
    FileSelect_ResetSlotChoice();
    gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_FILE_ACTIONS;
}
