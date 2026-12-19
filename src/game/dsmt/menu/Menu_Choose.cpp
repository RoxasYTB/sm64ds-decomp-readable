#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "dsmt/menu.h"
#include "dsmt/menu_sound.h"

#define MENU_MUSIC_STOP_FADE_FRAMES 80

void Menu_Choose(int choice) {
    Ov007Settings *settings = gMenuWork->settings;
    int filesFailed = (settings->filesFailed == 1);
    int minigamesFailed = (settings->minigamesFailed == 1);
    gMenuWork->pendingChoice = choice;
    MenuSound_StopAll(MENU_MUSIC_STOP_FADE_FRAMES);
    if (choice == MENU_CHOICE_FILE_SELECT) {
        if (filesFailed != 0 || minigamesFailed != 0) {
            gMenuWork->settings->dialogKind = MSGWIN_FILES_FAILED;
            gMenuWork->states[STATES_STEP]->requestedState = TITLE_DIALOG;
            return;
        }
    }
    if (choice == MENU_CHOICE_MINIGAMES) {
        if (minigamesFailed != 0) {
            gMenuWork->settings->dialogKind = MSGWIN_MINIGAMES_FAILED;
            gMenuWork->states[STATES_STEP]->requestedState = TITLE_DIALOG;
            return;
        }
    }
    if ((unsigned int)(choice - MENU_CHOICE_FILE_A) <= MENU_NUM_FILES - 1) {
        gMenuWork->states[STATES_STEP]->requestedState = FILE_LEAVE;
    } else {
        gMenuWork->states[STATES_STEP]->requestedState = TITLE_LEAVE;
    }
}
