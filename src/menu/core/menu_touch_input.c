#include "base_types.h"
#include "nitro/spi/spi_touch_panel.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_touch_input.h"

Ov007Touch *touch_create(void) {
    Ov007Touch *t = (Ov007Touch *)menu_mem_alloc(g_touch_heap_name, sizeof(Ov007Touch));
    touch_reset(t);
    return t;
}

void touch_reset(Ov007Touch *t) {
    t->held_frames = 0;
    t->released_frames = 0;
    t->countdown = 0;
    t->press_y = 0;
    t->press_x = t->press_y;
    t->release_y = 0;
    t->release_x = t->release_y;
    t->drag_y = 0;
    t->drag_x = t->drag_y;
    t->flags = 0;
    t->pad_40 = -1;
}

void touch_destroy(void *p) {
    menu_mem_free(p);
}

void touch_update(Ov007Touch *a, TPData *b) {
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
        a->last_down = a->cur;
        if (a->prev.touch == 0) {
            a->press_x = a->cur.x;
            a->press_y = a->cur.y;
            a->held_frames = 0;
            a->drag_y = 0;
            a->drag_x = a->drag_y;
            a->pad_40 = -1;
            a->delta_y = 0;
            a->delta_x = a->delta_y;
        } else {
            a->held_frames += 1;
            a->drag_x = a->cur.x - a->press_x;
            a->drag_y = a->cur.y - a->press_y;
            a->delta_x = a->cur.x - a->prev.x;
            a->delta_y = a->cur.y - a->prev.y;
        }
    } else {
        if (a->prev.touch == 0) {
            a->released_frames += 1;
        } else {
            a->released_frames = 0;
            a->release_x = a->cur.x;
            a->release_y = a->cur.y;
        }
    }

    a->countdown -= 1;
    if (a->countdown < 0)
        a->countdown = 0;
}

char g_touch_heap_name[] = "touch_panel";
