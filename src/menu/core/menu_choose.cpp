#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"

#define MENU_MUSIC_STOP_FADE_FRAMES 80

void menu_choose(int choice) {
    Ov007Settings *settings = g_menu_work->settings;
    int files_failed = (settings->files_failed == 1);
    int minigames_failed = (settings->minigames_failed == 1);
    g_menu_work->pending_choice = choice;
    menu_sound_stop_all(MENU_MUSIC_STOP_FADE_FRAMES);
    if (choice == MENU_CHOICE_FILE_SELECT) {
        if (files_failed != 0 || minigames_failed != 0) {
            g_menu_work->settings->dialog_kind = MSGWIN_FILES_FAILED;
            g_menu_work->states[STATES_STEP]->requested_state = TITLE_DIALOG;
            return;
        }
    }
    if (choice == MENU_CHOICE_MINIGAMES) {
        if (minigames_failed != 0) {
            g_menu_work->settings->dialog_kind = MSGWIN_MINIGAMES_FAILED;
            g_menu_work->states[STATES_STEP]->requested_state = TITLE_DIALOG;
            return;
        }
    }
    if ((unsigned int)(choice - MENU_CHOICE_FILE_A) <= MENU_NUM_FILES - 1) {
        g_menu_work->states[STATES_STEP]->requested_state = FILE_LEAVE;
    } else {
        g_menu_work->states[STATES_STEP]->requested_state = TITLE_LEAVE;
    }
}
