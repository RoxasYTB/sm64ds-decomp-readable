#ifndef OV007_TOUCH_H
#define OV007_TOUCH_H

#include "base_types.h"
#include "nitro/spi/spi_touch_panel.h"

typedef struct Ov007Touch {
    TPData raw;
    TPData cur;
    TPData prev;
    TPData last_down;
    u32 held_frames;
    u32 released_frames;
    s32 countdown;
    u32 flags;
    u16 press_x;
    u16 press_y;
    u16 release_x;
    u16 release_y;
    s16 drag_x;
    s16 drag_y;
    s16 delta_x;
    s16 delta_y;
    s32 pad_40;
} Ov007Touch;

typedef char Ov007TouchSizeMustBe0x44[sizeof(Ov007Touch) == 0x44 ? 1 : -1];

#endif
