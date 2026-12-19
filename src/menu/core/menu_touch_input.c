#include "base_types.h"
#include "nitro/spi/spi_touch_panel.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_touch_input.h"

MenuTouch* touch_create(void)
{
    MenuTouch* t = (MenuTouch*)menu_mem_alloc(g_touch_heap_name, sizeof(MenuTouch));
    touch_reset(t);
    return t;
}

void touch_reset(MenuTouch* t)
{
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

void touch_destroy(void* p)
{
    menu_mem_free(p);
}

void touch_update(MenuTouch* touch_ctx, TPData* touch_sample)
{
    touch_ctx->prev = touch_ctx->cur;
    touch_ctx->cur = touch_ctx->raw;
    if (touch_sample == 0) {
        TPData tp;

        TP_RequestCalibratedSampling(&tp);
        touch_ctx->raw.x = tp.x;
        touch_ctx->raw.y = tp.y;
        touch_ctx->raw.touch = tp.touch;
        touch_ctx->raw.validity = tp.validity;
    } else {
        touch_ctx->raw = *touch_sample;
    }
    touch_ctx->cur = touch_ctx->raw;

    if (touch_ctx->flags & 1) {
        if (touch_ctx->cur.touch == 0)
            touch_ctx->flags = ((const MenuTouch*)touch_ctx)->flags & ~1;
        else
            touch_ctx->cur.touch = 0;
    }

    if (touch_ctx->cur.touch != 0) {
        if (touch_ctx->cur.validity & 1) {
            if (touch_ctx->prev.touch != 0)
                touch_ctx->cur.x = touch_ctx->prev.x;
            else
                touch_ctx->cur.touch = 0;
        }
        if (touch_ctx->cur.validity & 2) {
            if (touch_ctx->prev.touch != 0)
                touch_ctx->cur.y = touch_ctx->prev.y;
            else
                touch_ctx->cur.touch = 0;
        }
    }

    if (touch_ctx->cur.touch != 0) {
        touch_ctx->last_down = touch_ctx->cur;
        if (touch_ctx->prev.touch == 0) {
            touch_ctx->press_x = touch_ctx->cur.x;
            touch_ctx->press_y = touch_ctx->cur.y;
            touch_ctx->held_frames = 0;
            touch_ctx->drag_y = 0;
            touch_ctx->drag_x = touch_ctx->drag_y;
            touch_ctx->pad_40 = -1;
            touch_ctx->delta_y = 0;
            touch_ctx->delta_x = touch_ctx->delta_y;
        } else {
            touch_ctx->held_frames += 1;
            touch_ctx->drag_x = touch_ctx->cur.x - touch_ctx->press_x;
            touch_ctx->drag_y = touch_ctx->cur.y - touch_ctx->press_y;
            touch_ctx->delta_x = touch_ctx->cur.x - touch_ctx->prev.x;
            touch_ctx->delta_y = touch_ctx->cur.y - touch_ctx->prev.y;
        }
    } else {
        if (touch_ctx->prev.touch == 0) {
            touch_ctx->released_frames += 1;
        } else {
            touch_ctx->released_frames = 0;
            touch_ctx->release_x = touch_ctx->cur.x;
            touch_ctx->release_y = touch_ctx->cur.y;
        }
    }

    touch_ctx->countdown -= 1;
    if (touch_ctx->countdown < 0)
        touch_ctx->countdown = 0;
}

char g_touch_heap_name[] = "touch_panel";
