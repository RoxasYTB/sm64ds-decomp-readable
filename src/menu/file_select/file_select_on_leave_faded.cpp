#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/file_select/file_select.h"

void FileSelect_OnLeaveFaded(void) {
    gMenuWork->states[STATES_STEP]->requestedState = FILE_CHOICE_READY;
}
