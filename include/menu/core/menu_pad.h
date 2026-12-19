#ifndef OV007_PAD_H
#define OV007_PAD_H

#include "base_types.h"

#define PAD_NUM_BUTTONS 12

typedef struct MenuPad {
    u16 keys;
    u16 prev_keys;

    u32 held_frames[PAD_NUM_BUTTONS];

    u32 released_frames[PAD_NUM_BUTTONS];

    int input_lock;

    s8 dir_x;
    s8 prev_dir_x;
    s8 dir_y;
    s8 prev_dir_y;
    s8 shoulder;
    s8 prev_shoulder;
    char pad_6e[2];
#ifdef __cplusplus
    void clear();
    void clear_frame_counts();
    static MenuPad* create(void);
    void refresh_frame(u16* src);
#endif
} MenuPad;

static inline int pad_get_input_lock(const MenuPad* pad)
{
    return pad->input_lock;
}

typedef char Ov007PadSizeMustBe0x70[sizeof(MenuPad) == 0x70 ? 1 : -1];

#endif
