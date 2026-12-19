#ifndef OV007_TOUCH_H
#define OV007_TOUCH_H

#include "base_types.h"
#include "nitro/spi/spi_touch_panel.h"

typedef struct Ov007Touch {
    TPData raw;
    TPData cur;
    TPData prev;
    TPData lastDown;
    u32 heldFrames;
    u32 releasedFrames;
    s32 countdown;
    u32 flags;
    u16 pressX;
    u16 pressY;
    u16 releaseX;
    u16 releaseY;
    s16 dragX;
    s16 dragY;
    s16 deltaX;
    s16 deltaY;
    s32 pad_40;
} Ov007Touch;

typedef char Ov007Touch_size_must_be_0x44[sizeof(Ov007Touch) == 0x44 ? 1 : -1];

#endif
