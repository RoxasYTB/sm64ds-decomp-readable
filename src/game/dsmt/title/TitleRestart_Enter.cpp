#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/title.h"

void TitleRestart_Enter(void) {
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
}
