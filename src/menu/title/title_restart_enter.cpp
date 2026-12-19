#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/title/title_screen.h"

void TitleRestart_Enter(void) {
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
}
