#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "menu_sound_ids.h"

extern int MenuSound_Play(int a);

/* Plays the sound of tapping `button`: the file buttons sound by the file
 * select's step, the backlight buttons by whether they change anything;
 * MENU_SOUND_TITLE_BUTTON for any other button. */
int ItemView_PlayChooseSound(int button)
{
    int sound = MENU_SOUND_TITLE_BUTTON;

    switch (button) {
    case BUTTON_FILE_SELECT:
        sound = 0;
        break;
    case BUTTON_VS:
        sound = 1;
        break;
    case BUTTON_MINIGAMES:
        sound = MENU_SOUND_TITLE_RECROOM;
        break;
    case BUTTON_FILE_A:
    case BUTTON_FILE_B:
    case BUTTON_FILE_C: {
        Ov007Work *work = gMenuWork;
        int slot = button - BUTTON_FILE_A;
        switch (work->states[STATES_STEP]->currentState) {
        case FILE_ACTION_BUTTONS:
            sound = MENU_SOUND_FILE_SELECT;
            break;
        case FILE_RECORDS_WAIT:
        case FILE_RECORDS_PICK:
            sound = MENU_SOUND_SCORE_SELECT;
            break;
        case FILE_COPY_PICK: {
            int selected = work->selectedSlot;
            if (selected == -1)
                sound = MENU_SOUND_COPY_SRC;
            else
                sound = (slot == selected) ? MENU_SOUND_COPY_CANCEL : MENU_SOUND_COPY_DST;
            break;
        }
        case FILE_ERASE_PICK:
            if (work->selectedSlot == -1)
                sound = MENU_SOUND_DEL_SELECT;
            break;
        case FILE_SLOTS:
            sound = MENU_SOUND_BUZZER;
            break;
        }
        break;
    }
    case BUTTON_FILE_MENU:
        sound = MENU_SOUND_FILEMENU;
        break;
    case BUTTON_BACK:
        sound = MENU_SOUND_TITLE_RETBUTTON;
        break;
    case BUTTON_SOUND_MODE:
    case BUTTON_SOUND_PREVIOUS:
    case BUTTON_SOUND_NEXT:
        sound = MENU_SOUND_OPTION_SOUNDMODE;
        break;
    case BUTTON_BACKLIGHT_ON: {
        Ov007Work *work = gMenuWork;
        if (work->settings->bootArgs->backlightOn != 0)
            sound = MENU_SOUND_OPTION_BL_NOCHG;
        else
            sound = MENU_SOUND_OPTION_BACKLIGHT;
        break;
    }
    case BUTTON_BACKLIGHT_OFF: {
        Ov007Work *work = gMenuWork;
        if (work->settings->bootArgs->backlightOn == 0)
            sound = MENU_SOUND_OPTION_BL_NOCHG;
        else
            sound = MENU_SOUND_OPTION_BACKLIGHT;
        break;
    }
    case BUTTON_SETTINGS_OK:
        sound = MENU_SOUND_OPTION_DECIDE;
        break;
    case BUTTON_YES:
    case BUTTON_NO: {
        Ov007Work *work = gMenuWork;
        switch (work->states[STATES_STEP]->currentState) {
        case FILE_COPY_PICK:
            sound = (button == BUTTON_YES) ? MENU_SOUND_OW_YES : MENU_SOUND_OW_NO;
            break;
        case FILE_ERASE_PICK:
            sound = (button == BUTTON_YES) ? MENU_SOUND_DEL_YES : MENU_SOUND_DEL_NO;
            break;
        }
        break;
    }
    }

    return MenuSound_Play(sound);
}
