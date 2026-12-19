#include "types.h"
#include "Ov007Pad.h"
#include "nitro/pad/pad.h"

#define PADSLOT_UP 0
#define PADSLOT_DOWN 1
#define PADSLOT_RIGHT 2
#define PADSLOT_LEFT 3
#define PADSLOT_A 4
#define PADSLOT_B 5
#define PADSLOT_X 6
#define PADSLOT_Y 7
#define PADSLOT_L 8
#define PADSLOT_R 9
#define PADSLOT_START 10
#define PADSLOT_SELECT 11
#define PADSLOT_COUNT 12 /* one held/released counter per slot above */

/* Reads the keys (KEYINPUT and the ARM7's X/Y, or *src when given) into the
 * pad, honours inputLock, sets the three axes and steps each button's held
 * and released frame counts. */
void Pad_Update(Ov007Pad *pad, u16 *src) {
    int flags[PADSLOT_COUNT];
    int i;
    u16 keys;

    for (i = 0; i < PADSLOT_COUNT; i++) {
        flags[i] = 0;
    }
    pad->prevKeys = pad->keys;
    if (src == 0) {
        pad->keys = PAD_Read();
    } else {
        pad->keys = *src;
    }
    if ((pad->inputLock & 1) != 0) {
        if (pad->keys == 0) {
            pad->inputLock = Pad_GetInputLock(pad) & ~1;
        } else {
            pad->keys = 0;
        }
    }
    pad->prevDirX = pad->dirX;
    pad->prevDirY = pad->dirY;
    pad->prevShoulder = pad->shoulder;
    pad->dirX = pad->dirY = pad->shoulder = 0;
    if ((pad->keys & PAD_KEY_UP) != 0) {
        pad->dirY = 1;
        flags[0] = 1;
    }
    if ((pad->keys & PAD_KEY_DOWN) != 0) {
        pad->dirY = -1;
        flags[1] = 1;
    }
    if ((pad->keys & PAD_KEY_RIGHT) != 0) {
        pad->dirX = 1;
        flags[2] = 1;
    }
    if ((pad->keys & PAD_KEY_LEFT) != 0) {
        pad->dirX = -1;
        flags[3] = 1;
    }
    if ((pad->keys & PAD_BUTTON_L) != 0) {
        pad->shoulder = 1;
        flags[PADSLOT_L] = 1;
    }
    if ((pad->keys & PAD_BUTTON_R) != 0) {
        pad->shoulder = -1;
        flags[PADSLOT_R] = 1;
    }
    keys = pad->keys;
    flags[PADSLOT_A] = keys & PAD_BUTTON_A;
    flags[PADSLOT_B] = keys & PAD_BUTTON_B;
    flags[PADSLOT_X] = keys & PAD_BUTTON_X;
    flags[PADSLOT_Y] = keys & PAD_BUTTON_Y;
    flags[PADSLOT_START] = keys & PAD_BUTTON_START;
    flags[PADSLOT_SELECT] = keys & PAD_BUTTON_SELECT;
    for (i = 0; i < PADSLOT_COUNT; i++) {
        if (flags[i] != 0) {
            pad->heldFrames[i]++;
            pad->releasedFrames[i] = 0;
        } else {
            pad->heldFrames[i] = 0;
            pad->releasedFrames[i]++;
        }
    }
}
