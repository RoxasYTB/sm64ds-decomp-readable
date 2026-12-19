#include "engine/input/input_devices.h"
#include "nitro/pad/pad_key_masks.h"
#include "engine/link/wireless_session.h"

#define PAD_KEYS_LEFT_RIGHT (PAD_KEY_RIGHT | PAD_KEY_LEFT)
#define PAD_KEYS_UP_DOWN    (PAD_KEY_UP | PAD_KEY_DOWN)
#define PAD_SOFT_RESET_COMBO (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)

void update_pad_data(void)
{
    PadSample* p = g_pad_data;
    int i;
    g_soft_reset_combo_pressed = 0;
    for (i = 0; i < PAD_PLAYERS; i++) {
        u16 keys = link_get_player_keys(i);
        u16 old;
        int changed;
        if ((keys & PAD_KEYS_LEFT_RIGHT) == PAD_KEYS_LEFT_RIGHT)
            keys &= ~PAD_KEYS_LEFT_RIGHT;
        if ((keys & PAD_KEYS_UP_DOWN) == PAD_KEYS_UP_DOWN)
            keys &= ~PAD_KEYS_UP_DOWN;
        if (keys == PAD_SOFT_RESET_COMBO)
            g_soft_reset_combo_pressed = 1;
        old = g_previous_keys[i];
        changed = keys ^ old;
        p->pressed = keys & changed;
        g_released_keys[i] = old & changed;
        g_previous_keys[i] = keys;
        p->held = keys;
        p++;
    }
}
