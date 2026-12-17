#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern void Menu_OpenFileSelect(void);

/* The screen-fade callback Title_UpdateLeave installs. Pending choice 9
 * clears the choice and runs Menu_OpenFileSelect; choice 8 sends states[0]
 * to state 6, any other states[1] to state 7. */
void Title_OnLeaveFaded(void) {
    Ov007Work *w = gMenuWork;
    int choice = w->pendingChoice;
    if (choice == 9) {
        w->choiceReady = 0;
        gMenuWork->pendingChoice = 0;
        Menu_OpenFileSelect();
        return;
    }
    if (choice == 8) {
        w->states[0]->requestedState = 6;
    } else {
        w->states[1]->requestedState = 7;
    }
}
