#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

extern void MenuSound_StopAll(int);

/* Records the menu choice and leaves for it: the file select after a failed
 * save read, or the minigames after a failed minigame read, first shows the
 * save-error dialog; a save file leaves through the file select's exit, any
 * other choice through the title's. */
void Menu_Choose(int choice) {
    Ov007Settings *settings = gMenuWork->settings;
    int filesFailed = (settings->filesFailed == 1);
    int minigamesFailed = (settings->minigamesFailed == 1);
    gMenuWork->pendingChoice = choice;
    MenuSound_StopAll(80);
    if (choice == MENU_CHOICE_FILE_SELECT) {
        if (filesFailed != 0 || minigamesFailed != 0) {
            gMenuWork->settings->dialogKind = 1;
            gMenuWork->states[STATES_STEP]->requestedState = TITLE_DIALOG;
            return;
        }
    }
    if (choice == MENU_CHOICE_MINIGAMES) {
        if (minigamesFailed != 0) {
            gMenuWork->settings->dialogKind = 2;
            gMenuWork->states[STATES_STEP]->requestedState = TITLE_DIALOG;
            return;
        }
    }
    if ((unsigned int)(choice - MENU_CHOICE_FILE_A) <= 2) {
        gMenuWork->states[STATES_STEP]->requestedState = FILE_LEAVE;
    } else {
        gMenuWork->states[STATES_STEP]->requestedState = TITLE_LEAVE;
    }
}
