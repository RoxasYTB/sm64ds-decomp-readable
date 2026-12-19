#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/file_select.h"

void FileSelect_OnLeaveFaded(void) {
    gMenuWork->states[STATES_STEP]->requestedState = FILE_CHOICE_READY;
}
