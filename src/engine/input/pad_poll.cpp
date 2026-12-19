#include "base_types.h"
#include "menu/core/menu_pad.h"
#include "nitro/pad/pad_input.h"
#include "menu/core/menu.h"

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
#define PADSLOT_COUNT 12

void MenuPad::refresh_frame(u16* src)
{
    int flags[PADSLOT_COUNT];
    int i;
    u16 keys;

    for (i = 0; i < PADSLOT_COUNT; i++) {
        flags[i] = 0;
    }
    prev_keys = this->keys;
    if (src == 0) {
        this->keys = PAD_Read();
    } else {
        this->keys = *src;
    }
    if ((input_lock & 1) != 0) {
        if (this->keys == 0) {
            input_lock = pad_get_input_lock(this) & ~1;
        } else {
            this->keys = 0;
        }
    }
    prev_dir_x = dir_x;
    prev_dir_y = dir_y;
    prev_shoulder = shoulder;
    dir_x = dir_y = shoulder = 0;
    if ((this->keys & PAD_KEY_UP) != 0) {
        dir_y = 1;
        flags[0] = 1;
    }
    if ((this->keys & PAD_KEY_DOWN) != 0) {
        dir_y = -1;
        flags[1] = 1;
    }
    if ((this->keys & PAD_KEY_RIGHT) != 0) {
        dir_x = 1;
        flags[2] = 1;
    }
    if ((this->keys & PAD_KEY_LEFT) != 0) {
        dir_x = -1;
        flags[3] = 1;
    }
    if ((this->keys & PAD_BUTTON_L) != 0) {
        shoulder = 1;
        flags[PADSLOT_L] = 1;
    }
    if ((this->keys & PAD_BUTTON_R) != 0) {
        shoulder = -1;
        flags[PADSLOT_R] = 1;
    }
    keys = this->keys;
    flags[PADSLOT_A] = keys & PAD_BUTTON_A;
    flags[PADSLOT_B] = keys & PAD_BUTTON_B;
    flags[PADSLOT_X] = keys & PAD_BUTTON_X;
    flags[PADSLOT_Y] = keys & PAD_BUTTON_Y;
    flags[PADSLOT_START] = keys & PAD_BUTTON_START;
    flags[PADSLOT_SELECT] = keys & PAD_BUTTON_SELECT;
    for (i = 0; i < PADSLOT_COUNT; i++) {
        if (flags[i] != 0) {
            held_frames[i]++;
            released_frames[i] = 0;
        } else {
            held_frames[i] = 0;
            released_frames[i]++;
        }
    }
}
