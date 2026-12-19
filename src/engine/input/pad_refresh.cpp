#include "engine/input/input_devices.h"
#include "nitro/pad/pad_key_masks.h"
#include "engine/link/wireless_session.h"

#define PAD_KEYS_LEFT_RIGHT (PAD_KEY_RIGHT | PAD_KEY_LEFT)
#define PAD_KEYS_UP_DOWN    (PAD_KEY_UP | PAD_KEY_DOWN)
#define PAD_SOFT_RESET_COMBO (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)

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
