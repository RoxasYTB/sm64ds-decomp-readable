#include "types.h"
#include "private/controller_input.h"
#include "nitro/pad/pad_keys.h"

#define PAD_PLAYERS 4 /* gPadData has one record per player */

#define PAD_KEYS_LEFT_RIGHT (PAD_KEY_RIGHT | PAD_KEY_LEFT)
#define PAD_KEYS_UP_DOWN    (PAD_KEY_UP | PAD_KEY_DOWN)
#define PAD_SOFT_RESET_COMBO (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)

extern unsigned char gSoftResetComboPressed;
extern u16 gReleasedKeys[4];
extern u16 gPreviousKeys[4];
extern PadData gPadData[4];

extern u16 Link_GetPlayerKeys(int idx);

void UpdatePadData(void) {
    PadData *p = gPadData;
    int i;
    gSoftResetComboPressed = 0;
    for (i = 0; i < PAD_PLAYERS; i++) {
        u16 keys = Link_GetPlayerKeys(i);
        u16 old;
        int changed;
        if ((keys & PAD_KEYS_LEFT_RIGHT) == PAD_KEYS_LEFT_RIGHT)
            keys &= ~PAD_KEYS_LEFT_RIGHT;
        if ((keys & PAD_KEYS_UP_DOWN) == PAD_KEYS_UP_DOWN)
            keys &= ~PAD_KEYS_UP_DOWN;
        /* L+R+START+SELECT: the soft reset combo (SoftReset.cpp). */
        if (keys == PAD_SOFT_RESET_COMBO)
            gSoftResetComboPressed = 1;
        old = gPreviousKeys[i];
        changed = keys ^ old;
        p->pressed = keys & changed;
        gReleasedKeys[i] = old & changed;
        gPreviousKeys[i] = keys;
        p->held = keys;
        p++;
    }
}
