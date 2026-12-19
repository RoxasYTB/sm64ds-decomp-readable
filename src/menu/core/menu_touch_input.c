#include "base_types.h"
#include "nitro/spi/spi_touch_panel.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_touch_input.h"

Ov007Touch *Touch_Create(void) {
    Ov007Touch *t = (Ov007Touch *)MenuMem_Alloc(gTouchHeapName, sizeof(Ov007Touch));
    Touch_Reset(t);
    return t;
}

void Touch_Reset(Ov007Touch *t) {
    t->heldFrames = 0;
    t->releasedFrames = 0;
    t->countdown = 0;
    t->pressY = 0;
    t->pressX = t->pressY;
    t->releaseY = 0;
    t->releaseX = t->releaseY;
    t->dragY = 0;
    t->dragX = t->dragY;
    t->flags = 0;
    t->pad_40 = -1;
}

void Touch_Destroy(void *p) {
    MenuMem_Free(p);
}

void Touch_Update(Ov007Touch *a, TPData *b) {
    a->prev = a->cur;
    a->cur = a->raw;
    if (b == 0) {
        TPData tp;

        TP_RequestCalibratedSampling(&tp);
        a->raw.x = tp.x;
        a->raw.y = tp.y;
        a->raw.touch = tp.touch;
        a->raw.validity = tp.validity;
    } else {
        a->raw = *b;
    }
    a->cur = a->raw;

    if (a->flags & 1) {
        if (a->cur.touch == 0)
            a->flags = ((const Ov007Touch *)a)->flags & ~1;
        else
            a->cur.touch = 0;
    }

    if (a->cur.touch != 0) {
        if (a->cur.validity & 1) {
            if (a->prev.touch != 0)
                a->cur.x = a->prev.x;
            else
                a->cur.touch = 0;
        }
        if (a->cur.validity & 2) {
            if (a->prev.touch != 0)
                a->cur.y = a->prev.y;
            else
                a->cur.touch = 0;
        }
    }

    if (a->cur.touch != 0) {
        a->lastDown = a->cur;
        if (a->prev.touch == 0) {
            a->pressX = a->cur.x;
            a->pressY = a->cur.y;
            a->heldFrames = 0;
            a->dragY = 0;
            a->dragX = a->dragY;
            a->pad_40 = -1;
            a->deltaY = 0;
            a->deltaX = a->deltaY;
        } else {
            a->heldFrames += 1;
            a->dragX = a->cur.x - a->pressX;
            a->dragY = a->cur.y - a->pressY;
            a->deltaX = a->cur.x - a->prev.x;
            a->deltaY = a->cur.y - a->prev.y;
        }
    } else {
        if (a->prev.touch == 0) {
            a->releasedFrames += 1;
        } else {
            a->releasedFrames = 0;
            a->releaseX = a->cur.x;
            a->releaseY = a->cur.y;
        }
    }

    a->countdown -= 1;
    if (a->countdown < 0)
        a->countdown = 0;
}

char gTouchHeapName[] = "touch_panel";
