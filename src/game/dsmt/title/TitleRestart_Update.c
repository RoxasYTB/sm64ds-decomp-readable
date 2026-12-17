#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* SCREEN_TITLE_RESTART: goes straight back to the title, whose enter
 * handler swaps the figure and replays the opening. */
void TitleRestart_Update(void) {
    gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_TITLE;
}
