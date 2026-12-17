#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

extern int MenuSound_Play(int a);

/* Plays the sound of tapping `button`: the file buttons sound by the file
 * select's step, the backlight buttons by whether they change anything;
 * sound 0x14 for any other button. */
int ItemView_PlayChooseSound(int button)
{
    int sound = 0x14;

    switch (button) {
    case BUTTON_FILE_SELECT:
        sound = 0;
        break;
    case BUTTON_VS:
        sound = 1;
        break;
    case BUTTON_MINIGAMES:
        sound = 2;
        break;
    case BUTTON_FILE_A:
    case BUTTON_FILE_B:
    case BUTTON_FILE_C: {
        Ov007Work *work = gMenuWork;
        int slot = button - BUTTON_FILE_A;
        switch (work->states[STATES_STEP]->currentState) {
        case FILE_ACTION_BUTTONS:
            sound = 6;
            break;
        case FILE_RECORDS_WAIT:
        case FILE_RECORDS_PICK:
            sound = 7;
            break;
        case FILE_COPY_PICK: {
            int selected = work->selectedSlot;
            if (selected == -1)
                sound = 8;
            else
                sound = (slot == selected) ? 0xc : 9;
            break;
        }
        case FILE_ERASE_PICK:
            if (work->selectedSlot == -1)
                sound = 0xd;
            break;
        case FILE_SLOTS:
            sound = 0x12;
            break;
        }
        break;
    }
    case 21:
        sound = 0x13;
        break;
    case BUTTON_BACK:
        sound = 0x15;
        break;
    case 9:
    case BUTTON_SOUND_PREVIOUS:
    case BUTTON_SOUND_NEXT:
        sound = 0x16;
        break;
    case BUTTON_BACKLIGHT_ON: {
        Ov007Work *work = gMenuWork;
        if (work->settings->bootArgs->backlightOn != 0)
            sound = 0x19;
        else
            sound = 0x18;
        break;
    }
    case BUTTON_BACKLIGHT_OFF: {
        Ov007Work *work = gMenuWork;
        if (work->settings->bootArgs->backlightOn == 0)
            sound = 0x19;
        else
            sound = 0x18;
        break;
    }
    case 8:
        sound = 0x17;
        break;
    case 22:
    case 23: {
        Ov007Work *work = gMenuWork;
        switch (work->states[STATES_STEP]->currentState) {
        case FILE_COPY_PICK:
            sound = (button == 22) ? 0xa : 0xb;
            break;
        case FILE_ERASE_PICK:
            sound = (button == 22) ? 0xe : 0xf;
            break;
        }
        break;
    }
    }

    return MenuSound_Play(sound);
}
