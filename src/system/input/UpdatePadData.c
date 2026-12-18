#include "types.h"
#include "private/controller_input.h"

extern unsigned char gSoftResetComboPressed;
extern u16 gReleasedKeys[4];
extern u16 gPreviousKeys[4];
extern PadData gPadData[4];

extern u16 Link_GetPlayerKeys(int idx);

void UpdatePadData(void) {
    PadData *p = gPadData;
    int i;
    gSoftResetComboPressed = 0;
    for (i = 0; i < 4; i++) {
        u16 keys = Link_GetPlayerKeys(i);
        u16 old;
        int changed;
        if ((keys & 0x30) == 0x30)
            keys &= ~0x30;
        if ((keys & 0xc0) == 0xc0)
            keys &= ~0xc0;
        /* L+R+START+SELECT: the soft reset combo (func_0202345c.cpp). */
        if (keys == 0x30c)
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
