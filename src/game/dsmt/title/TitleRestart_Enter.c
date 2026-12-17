#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Enter handler of screen 6 (title restart, after the title's idle
 * timeout): clears the pending choice. */
void TitleRestart_Enter(void) {
    gMenuWork->pendingChoice = 0;
}
