#include "Ov007MenuState.h"
#include "Ov007Work.h"

/* Clears the pending choice; Menu_UpdateScreens calls it for its case 6. */
void TitleRestart_Enter(void) {
    gMenuWork->pendingChoice = 0;
}
