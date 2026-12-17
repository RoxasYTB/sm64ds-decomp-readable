#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Enter handler of SCREEN_TITLE_RESTART (the title idled out): clears the
 * pending choice. */
void TitleRestart_Enter(void) {
    gMenuWork->pendingChoice = MENU_CHOICE_NONE;
}
