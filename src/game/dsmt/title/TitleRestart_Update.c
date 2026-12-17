#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Screen 6 update: sends states[0] back to the title (0), whose enter
 * handler swaps the figure. */
void TitleRestart_Update(void) {
    gMenuWork->states[0]->requestedState = 0;
}
