#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

extern int MenuSound_Play(int a);

/* Plays the sound for choosing item `code` (MenuSound_Play): file
 * slots depend on the file select's states[1] state, backlight buttons on
 * the setting; 0x14 for anything unlisted. */
int ItemView_PlayChooseSound(int code)
{
    int r1 = 0x14;

    switch (code) {
    case 0:
        r1 = 0;
        break;
    case 1:
        r1 = 1;
        break;
    case 2:
        r1 = 2;
        break;
    case 14:
    case 15:
    case 16: {
        Ov007Work *p0 = gMenuWork;
        int r3 = code - 0xe;
        switch (p0->states[1]->currentState) {
        case 0:
            r1 = 6;
            break;
        case 2:
        case 3:
            r1 = 7;
            break;
        case 7: {
            int slot = p0->selectedSlot;
            if (slot == -1)
                r1 = 8;
            else
                r1 = (r3 == slot) ? 0xc : 9;
            break;
        }
        case 9:
            if (p0->selectedSlot == -1)
                r1 = 0xd;
            break;
        case 1:
            r1 = 0x12;
            break;
        }
        break;
    }
    case 21:
        r1 = 0x13;
        break;
    case 20:
        r1 = 0x15;
        break;
    case 9:
    case 10:
    case 11:
        r1 = 0x16;
        break;
    case 12: {
        Ov007Work *p0 = gMenuWork;
        if (p0->settings->bootArgs->backlightOn != 0)
            r1 = 0x19;
        else
            r1 = 0x18;
        break;
    }
    case 13: {
        Ov007Work *p0 = gMenuWork;
        if (p0->settings->bootArgs->backlightOn == 0)
            r1 = 0x19;
        else
            r1 = 0x18;
        break;
    }
    case 8:
        r1 = 0x17;
        break;
    case 22:
    case 23: {
        Ov007Work *p0 = gMenuWork;
        switch (p0->states[1]->currentState) {
        case 7:
            r1 = (code == 22) ? 0xa : 0xb;
            break;
        case 9:
            r1 = (code == 22) ? 0xe : 0xf;
            break;
        }
        break;
    }
    }

    return MenuSound_Play(r1);
}
