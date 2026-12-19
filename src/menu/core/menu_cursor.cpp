#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/item/item_state.h"
#include "menu/core/menu_pad.h"
#include "menu/core/touch_state.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_sound_ids.h"
#include "nitro/pad/pad_input.h"
#include "menu/core/menu_pad_ids.h"
#include "menu/core/menu_cursor.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"

#define CURSOR_TO_BACKLIGHT  0xfd
#define CURSOR_TO_STEP_ITEM  0xfe
#define CURSOR_PARKED        0xff
#define MENU_REPEAT_DELAY    20
#define MENU_REPEAT_INTERVAL 10

#define CURSOR_MODE_TITLE           0
#define CURSOR_MODE_SETTINGS_BUTTON 1
#define CURSOR_MODE_SETTINGS        2
#define CURSOR_MODE_FILE_SLOT       3
#define CURSOR_MODE_FILE_MENU       4
#define CURSOR_MODE_CONFIRM         5

#define CURSOR_OFFSET_TALL  22
#define CURSOR_OFFSET_SHORT 16
#define CURSOR_OFFSET_RIGHT 32
#define CURSOR_OFFSET_LEFT  25

#define CURSOR_DEPTH_SETTINGS_BUTTON (-0x10c0)
#define CURSOR_DEPTH_DEFAULT         (-0x10c8)
#define CURSOR_DEPTH_INIT            (-0x10ff)

#define CURSOR_POLYGON_ID          0x21
#define CURSOR_SHADOW_ALPHA_DROP   0x14
#define CURSOR_NUDGE_FRAMES        4
#define CURSOR_NUDGE_PIXELS        6

typedef struct Ov007Cursor {
    Ov007MenuState* state;
    Ov007Sprite* sprite;

    int mode;

    s16 nudge_x;
    s16 nudge_y;

    int confirm;

    int dir_pressed;

    int return_state;
} Ov007Cursor;

typedef char Ov007CursorSizeMustBe0x1c[sizeof(Ov007Cursor) == 0x1c ? 1 : -1];

Ov007Cursor* s_cursor;
int g_cursor_confirm_toggle;

void cursor_touch_item(TPData* sample)
{
    Ov007Item* item = g_menu_work->item_views[s_cursor->state->current_state]->item;
    int x = item->pos_x;
    int y = item->pos_y;
    sample->x = x >> 0xc;
    sample->y = y >> 0xc;
    sample->touch = 1;
    sample->validity = 0;
}

void cursor_get_mode_offset(int mode, s16* dx, s16* dy)
{
    *dy = 0;
    *dx = *dy;
    switch (mode) {
        case CURSOR_MODE_TITLE:
            *dy = *dy - CURSOR_OFFSET_TALL;
            break;
        case CURSOR_MODE_SETTINGS_BUTTON:
            *dy = CURSOR_OFFSET_SHORT;
            break;
        case CURSOR_MODE_SETTINGS:
            *dx = CURSOR_OFFSET_RIGHT;
            break;
        case CURSOR_MODE_FILE_SLOT:
            *dy = -CURSOR_OFFSET_TALL;
            break;
        case CURSOR_MODE_FILE_MENU:
            *dy = -CURSOR_OFFSET_SHORT;
            break;
        case CURSOR_MODE_CONFIRM:
            *dx = -CURSOR_OFFSET_LEFT;
            break;
    }
}

void cursor_set_sprite_mode(Ov007Sprite* sprite, int idx)
{
    sprite->frames[0] = g_menu_work->textures[g_cursor_mode_textures[idx]];
    sprite->tex_s = g_cursor_mode_tex_coords[idx * 2];
    sprite->tex_t = g_cursor_mode_tex_coords_t[idx * 2];
    sprite->width = g_cursor_mode_sizes[idx * 2];
    sprite->height = g_cursor_mode_sizes_height[idx * 2];
    sprite->shadow_polygon_id = g_cursor_mode_shadow_polygon_ids[idx];
    sprite->shadow_offset.x = g_cursor_mode_shadow_offsets[idx * 2];
    sprite->shadow_offset.y = g_cursor_mode_shadow_offsets_y[idx * 2];
    if (idx == CURSOR_MODE_SETTINGS_BUTTON)
        sprite->depth = CURSOR_DEPTH_SETTINGS_BUTTON;
    else
        sprite->depth = CURSOR_DEPTH_DEFAULT;
    sprite->size_for_camera(g_menu_work->cameras[1]);
}

void cursor_update_mode(void)
{
    int mode;
    short st = s_cursor->state->current_state;
    switch (st) {
        case BUTTON_FILE_SELECT:
        case BUTTON_VS:
        case BUTTON_MINIGAMES:
            mode = CURSOR_MODE_TITLE;
            break;
        case BUTTON_SETTINGS:
            mode = CURSOR_MODE_SETTINGS_BUTTON;
            break;
        case BUTTON_SETTINGS_OK:
        case BUTTON_SOUND_MODE:
        case BUTTON_SOUND_PREVIOUS:
        case BUTTON_SOUND_NEXT:
        case BUTTON_BACKLIGHT_ON:
        case BUTTON_BACKLIGHT_OFF:
            mode = CURSOR_MODE_SETTINGS;
            g_menu_work->chosen_item_id = st;
            break;
        case BUTTON_FILE_A:
        case BUTTON_FILE_B:
        case BUTTON_FILE_C:
            mode = CURSOR_MODE_FILE_SLOT;
            break;
        case BUTTON_RECORDS:
        case BUTTON_COPY:
        case BUTTON_ERASE:
        case BUTTON_BACK:
        case BUTTON_FILE_MENU:
            mode = CURSOR_MODE_FILE_MENU;
            break;
        case BUTTON_YES:
        case BUTTON_NO:
            mode = CURSOR_MODE_CONFIRM;
            break;
        default:
            break;
    }
    s_cursor->mode = mode;
    cursor_set_sprite_mode(s_cursor->sprite, mode);
}

int cursor_next_state(void)
{
    int cur;
    int play_sound = 1;
    int dir;
    Ov007MenuState* p;
    int next;

    p = s_cursor->state;
    dir = s_cursor->dir_pressed;
    cur = p->current_state;
    next = p->requested_state;

    switch (cur) {
        case CURSOR_PARKED:
            play_sound = 0;
            break;
        case BUTTON_FILE_SELECT:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_MINIGAMES;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_VS;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_SETTINGS;
            break;
        case BUTTON_VS:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_FILE_SELECT;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_MINIGAMES;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_SETTINGS;
            break;
        case BUTTON_MINIGAMES:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_VS;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_FILE_SELECT;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_SETTINGS;
            break;
        case BUTTON_SETTINGS:
            if (dir == MENU_PAD_DOWN) {
                next = p->previous_state;
            }
            break;
        case BUTTON_SETTINGS_OK:
            if (dir == MENU_PAD_UP) {
                next = CURSOR_TO_BACKLIGHT;
            }
            break;
        case BUTTON_SOUND_MODE:
            if (dir == MENU_PAD_DOWN) {
                next = CURSOR_TO_BACKLIGHT;
            } else if (dir == MENU_PAD_RIGHT || s_cursor->confirm != 0) {
                play_sound = 0;
                s_cursor->confirm = 0;
                next = BUTTON_SOUND_NEXT;
            } else if (dir == MENU_PAD_LEFT) {
                play_sound = 0;
                s_cursor->confirm = 0;
                next = BUTTON_SOUND_PREVIOUS;
            }
            break;
        case BUTTON_SOUND_PREVIOUS:
        case BUTTON_SOUND_NEXT:
            if (p->state_ticks == 0) {
                s_cursor->confirm = 1;
                next = BUTTON_SOUND_MODE;
            }
            break;
        case BUTTON_BACKLIGHT_ON:
        case BUTTON_BACKLIGHT_OFF:
            if (dir == MENU_PAD_UP) {
                next = BUTTON_SOUND_MODE;
            } else if (dir == MENU_PAD_DOWN) {
                next = BUTTON_SETTINGS_OK;
            } else if (p->state_ticks == 0
                       && (u16)(s16)(p->previous_state - BUTTON_BACKLIGHT_ON)
                               <= BUTTON_BACKLIGHT_OFF - BUTTON_BACKLIGHT_ON) {
                s_cursor->confirm = 1;
            } else {
                int t;
                if (dir == MENU_PAD_RIGHT || ((t = s_cursor->confirm) != 0 && cur == BUTTON_BACKLIGHT_ON)) {
                    p->current_state = BUTTON_BACKLIGHT_ON;
                    play_sound = 0;
                    s_cursor->confirm = 0;
                    next = BUTTON_BACKLIGHT_OFF;
                } else if (dir == MENU_PAD_LEFT || (t != 0 && cur == BUTTON_BACKLIGHT_OFF)) {
                    p->current_state = BUTTON_BACKLIGHT_OFF;
                    play_sound = 0;
                    s_cursor->confirm = 0;
                    next = BUTTON_BACKLIGHT_ON;
                }
            }
            break;
        case BUTTON_FILE_A:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_FILE_B;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_FILE_C;
            else if (dir == MENU_PAD_DOWN)
                next = CURSOR_TO_STEP_ITEM;
            break;
        case BUTTON_FILE_B:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_FILE_C;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_FILE_A;
            else if (dir == MENU_PAD_DOWN)
                next = CURSOR_TO_STEP_ITEM;
            break;
        case BUTTON_FILE_C:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_FILE_A;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_FILE_B;
            else if (dir == MENU_PAD_DOWN)
                next = CURSOR_TO_STEP_ITEM;
            break;
        case BUTTON_RECORDS:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_COPY;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_ERASE;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_FILE_A;
            else if (dir == MENU_PAD_DOWN)
                next = BUTTON_BACK;
            break;
        case BUTTON_COPY:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_ERASE;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_RECORDS;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_FILE_B;
            else if (dir == MENU_PAD_DOWN)
                next = BUTTON_BACK;
            break;
        case BUTTON_ERASE:
            if (dir == MENU_PAD_RIGHT)
                next = BUTTON_RECORDS;
            else if (dir == MENU_PAD_LEFT)
                next = BUTTON_COPY;
            else if (dir == MENU_PAD_UP)
                next = BUTTON_FILE_C;
            else if (dir == MENU_PAD_DOWN)
                next = BUTTON_BACK;
            break;
        case BUTTON_BACK:
            if (dir == MENU_PAD_LEFT
                && g_menu_work->states[STATES_STEP]->current_state == FILE_ACTION_BUTTONS) {
                next = BUTTON_FILE_MENU;
            } else if (dir == MENU_PAD_UP) {
                if (g_menu_work->states[STATES_STEP]->current_state == FILE_SLOTS) {
                    next = BUTTON_ERASE;
                } else {
                    next = p->previous_state;
                    if ((u16)(s16)(next - BUTTON_FILE_A) > BUTTON_FILE_C - BUTTON_FILE_A) {
                        next = BUTTON_FILE_C;
                    }
                }
            }
            break;
        case BUTTON_FILE_MENU:
            if (dir == MENU_PAD_UP) {
                next = p->previous_state;
                if ((u16)(s16)(next - BUTTON_FILE_A) > BUTTON_FILE_C - BUTTON_FILE_A) {
                    next = BUTTON_FILE_B;
                }
            } else if (dir == MENU_PAD_RIGHT) {
                next = BUTTON_BACK;
            }
            break;
        case BUTTON_YES:
            if (dir == MENU_PAD_RIGHT) {
                next = BUTTON_NO;
            }
            break;
        case BUTTON_NO:
            if (dir == MENU_PAD_LEFT) {
                next = BUTTON_YES;
            }
            break;
    }

    if (next != CURSOR_TO_BACKLIGHT) {
        if (next == CURSOR_TO_STEP_ITEM) {
            int st = g_menu_work->states[STATES_STEP]->current_state;
            switch (st) {
                case FILE_ACTION_BUTTONS:
                    next = (cur == BUTTON_FILE_C) ? BUTTON_BACK : BUTTON_FILE_MENU;
                    break;
                case FILE_SLOTS:
                    switch (cur) {
                        case BUTTON_FILE_A:
                            next = BUTTON_RECORDS;
                            break;
                        case BUTTON_FILE_B:
                            next = BUTTON_COPY;
                            break;
                        case BUTTON_FILE_C:
                            next = BUTTON_ERASE;
                            break;
                    }
                    break;
                default:
                    next = BUTTON_BACK;
                    break;
            }
        }
    } else {
        u8 b = g_menu_work->settings->boot_args->backlight_on;
        next = (b != 0) ? BUTTON_BACKLIGHT_ON : BUTTON_BACKLIGHT_OFF;
    }

    if (s_cursor->state->requested_state != next) {
        if (dir == MENU_PAD_RIGHT) {
            s_cursor->nudge_x = 1;
            s_cursor->nudge_y = 0;
        } else if (dir == MENU_PAD_LEFT) {
            s_cursor->nudge_x = -1;
            s_cursor->nudge_y = 0;
        } else if (dir == MENU_PAD_UP) {
            s_cursor->nudge_x = 0;
            s_cursor->nudge_y = -1;
        } else if (dir == MENU_PAD_DOWN) {
            s_cursor->nudge_x = 0;
            s_cursor->nudge_y = 1;
        }
        if (play_sound != 0) {
            menu_sound_play(
                    (s_cursor->mode != CURSOR_MODE_SETTINGS) ? MENU_SOUND_TITLE_CUR_MOVE
                                                             : MENU_SOUND_TITLE_CONFIG_BUT
            );
        }
    }
    return next;
}

void cursor_update_state(void)
{
    Ov007MenuState* p0 = s_cursor->state;

    if (p0->state_ticks == 0) {
        if (p0->previous_state == CURSOR_PARKED) {
            s_cursor->nudge_x = 0;
            s_cursor->nudge_y = 1;
        }
        cursor_update_mode();
    }

    {
        int state1_value = g_menu_work->states[STATES_SCREEN]->current_state;

        switch (state1_value) {
            case SCREEN_TITLE: {
                Ov007MenuState* s2 = g_menu_work->states[STATES_STEP];
                int state2_value = s2->current_state;
                switch (state2_value) {
                    case TITLE_IDLE:
                        if (s2->requested_state == -1)
                            s_cursor->state->requested_state = cursor_next_state();
                        else
                            s_cursor->state->requested_state = CURSOR_PARKED;
                        break;
                    case TITLE_SETTINGS:
                        if (s2->state_ticks <= 1) {
                            {
                                Ov007Pad* o = g_menu_work->pad;
                                o->input_lock = pad_get_input_lock(o) | 1;
                            }
                            g_menu_work->pad->clear_frame_counts();
                        }
                        if (g_menu_work->states[STATES_STEP]->requested_state == -1)
                            s_cursor->state->requested_state = cursor_next_state();
                        else
                            s_cursor->state->requested_state = CURSOR_PARKED;
                        break;
                    default:
                        s_cursor->state->requested_state = CURSOR_PARKED;
                        break;
                }
                break;
            }
            case SCREEN_FILE_SELECT: {
                Ov007MenuState* s2 = g_menu_work->states[STATES_STEP];
                if (s2->state_ticks == 0) {
                    int state3_value = s2->current_state;
                    switch (state3_value) {
                        case FILE_ACTION_BUTTONS: {
                            Ov007MenuState* p = s_cursor->state;
                            int cur = p->current_state;
                            if ((u16)(s16)(cur - BUTTON_RECORDS) <= BUTTON_ERASE - BUTTON_RECORDS)
                                p->requested_state = BUTTON_FILE_MENU;
                            break;
                        }
                        case FILE_SLOTS: {
                            Ov007MenuState* p = s_cursor->state;
                            if (p->current_state == BUTTON_FILE_MENU)
                                p->requested_state = BUTTON_RECORDS;
                            break;
                        }
                        case FILE_RECORDS_PICK:
                        case FILE_COPY_PICK:
                        case FILE_ERASE_PICK: {
                            Ov007MenuState* p = s_cursor->state;
                            int cur = p->current_state;
                            if ((u16)(s16)(cur - BUTTON_RECORDS) <= BUTTON_ERASE - BUTTON_RECORDS)
                                p->requested_state = BUTTON_FILE_A;
                            break;
                        }
                        case FILE_LEAVE:
                        case FILE_CHOICE_READY:
                            s_cursor->state->requested_state = CURSOR_PARKED;
                            return;
                        default:
                            break;
                    }
                }

                {
                    int a;
                    int b;
                    Ov007MenuState* p;
                    int cur;
                    s_cursor->state->requested_state = cursor_next_state();
                    p = s_cursor->state;
                    cur = p->current_state;
                    a = 1;
                    if (cur != BUTTON_YES && cur != BUTTON_NO)
                        a = 0;
                    b = (g_menu_work->item_views[BUTTON_YES]->item->state->current_state == 0);
                    if (a == 0 && b != 0) {
                        p->requested_state = BUTTON_NO;
                        if (s_cursor->state->current_state == CURSOR_PARKED)
                            menu_sound_play(MENU_SOUND_TITLE_CUR_APPER);
                        s_cursor->return_state = s_cursor->state->current_state;
                        s_cursor->nudge_x = 1;
                        s_cursor->nudge_y = 0;
                    } else if (a != 0 && b == 0) {
                        int old = s_cursor->return_state;
                        s_cursor->return_state = -1;
                        s_cursor->state->requested_state = old;
                        s_cursor->nudge_x = 0;
                        s_cursor->nudge_y = 1;
                    }
                }
                break;
            }
            default:
                s_cursor->state->requested_state = CURSOR_PARKED;
                break;
        }
    }

    {
        Ov007MenuState* p = s_cursor->state;
        int cur = p->current_state;
        if ((u16)(s16)(cur - BUTTON_FILE_A) <= BUTTON_FILE_C - BUTTON_FILE_A)
            s_cursor->return_state = cur;
    }
}

void cursor_update_parked(void)
{
    Ov007Work* g = g_menu_work;
    int state1_value = g->states[STATES_SCREEN]->current_state;

    switch (state1_value) {
        case SCREEN_TITLE: {
            int state2_value = g->states[STATES_STEP]->current_state;
            switch (state2_value) {
                case TITLE_IDLE: {
                    int accept = 0;
                    int pressed = 0;
                    if (input_lock_is_set(0) == 0) {
                        Ov007Pad* p = g_menu_work->pad;
                        if (p->keys & ~p->prev_keys)
                            pressed = 1;
                    }
                    if (pressed) {
                        Ov007Pad* p2 = g_menu_work->pad;
                        if ((p2->keys & PAD_BUTTON_B) == 0)
                            accept = 1;
                    }
                    if (accept == 0)
                        return;
                    s_cursor->state->requested_state = BUTTON_FILE_SELECT;
                    menu_sound_play(MENU_SOUND_TITLE_CUR_APPER);
                    return;
                }
                case TITLE_SETTINGS:
                    s_cursor->state->requested_state = BUTTON_SOUND_MODE;
                    return;
            }
            return;
        }
        case SCREEN_FILE_SELECT: {
            int accept = 0;
            int pressed = 0;
            int st;
            if (input_lock_is_set(0) == 0) {
                Ov007Pad* p = g_menu_work->pad;
                if (p->keys & ~p->prev_keys)
                    pressed = 1;
            }
            if (pressed) {
                Ov007Pad* p2 = g_menu_work->pad;
                if ((p2->keys & PAD_BUTTON_B) == 0)
                    accept = 1;
            }
            if (accept == 0)
                return;
            st = g_menu_work->states[STATES_STEP]->current_state;
            if (st == FILE_CHOICE_READY)
                return;
            if (st == FILE_LEAVE)
                return;
            s_cursor->state->requested_state = BUTTON_FILE_A;
            menu_sound_play(MENU_SOUND_TITLE_CUR_APPER);
            return;
        }
    }
}

void cursor_create(void)
{
    Ov007Sprite* sprite;
    if (s_cursor != 0)
        return;
    s_cursor = (Ov007Cursor*)menu_mem_alloc(0, sizeof(Ov007Cursor));
    s_cursor->state = (Ov007MenuState*)Ov007MenuState::create(CURSOR_PARKED);
    s_cursor->sprite = sprite_create(1);
    s_cursor->mode = 1;
    s_cursor->dir_pressed = -1;
    s_cursor->confirm = 0;
    s_cursor->return_state = -1;
    s_cursor->nudge_y = 0;
    s_cursor->nudge_x = s_cursor->nudge_y;
    sprite = s_cursor->sprite;
    sprite->polygon_id = CURSOR_POLYGON_ID;
    sprite->tex_color0 = 1;
    sprite->draw_flags |= SPRITE_DRAW_SHADOW;
    sprite->shadow_alpha_drop = CURSOR_SHADOW_ALPHA_DROP;
    sprite->depth = CURSOR_DEPTH_INIT;
}

void cursor_destroy(void)
{
    if (s_cursor == 0)
        return;
    menu_state_free(s_cursor->state);
    s_cursor->sprite->destroy();
    menu_mem_free(s_cursor);
    s_cursor = 0;
}

void cursor_update(TPData* sample)
{
    unsigned int* held;
    int dir;
    int accept;

    s_cursor->confirm = 0;
    held = g_menu_work->pad->held_frames;

    if (input_lock_is_set(0) != 0) {
        dir = -1;
    } else if (held[MENU_PAD_UP] == 1
               || (held[MENU_PAD_UP] >= MENU_REPEAT_DELAY
                   && FX_ModS32(held[MENU_PAD_UP] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_UP;
    } else if (held[MENU_PAD_DOWN] == 1
               || (held[MENU_PAD_DOWN] >= MENU_REPEAT_DELAY
                   && FX_ModS32(held[MENU_PAD_DOWN] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_DOWN;
    } else if (held[MENU_PAD_RIGHT] == 1
               || (held[MENU_PAD_RIGHT] >= MENU_REPEAT_DELAY
                   && FX_ModS32(held[MENU_PAD_RIGHT] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_RIGHT;
    } else if (held[MENU_PAD_LEFT] == 1
               || (held[MENU_PAD_LEFT] >= MENU_REPEAT_DELAY
                   && FX_ModS32(held[MENU_PAD_LEFT] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_LEFT;
    } else {
        dir = -1;
    }

    s_cursor->dir_pressed = dir;

    accept = 0;
    if (input_lock_is_set(0) == 0) {
        Ov007Pad* p = g_menu_work->pad;
        int flag = 1;
        if (p->held_frames[MENU_PAD_A] != 1) {
            if (p->held_frames[MENU_PAD_START] != 1)
                flag = accept;
        }
        if (flag != 0)
            accept = 1;
    }
    s_cursor->confirm = accept;
    menu_state_update(s_cursor->state);

    if (s_cursor->state->current_state != CURSOR_PARKED) {
        cursor_update_state();
        if (s_cursor->confirm == 0) {
            return;
        }
        g_cursor_confirm_toggle = g_cursor_confirm_toggle == 0;
        cursor_touch_item(sample);
        return;
    }

    cursor_update_parked();
}

void cursor_draw(void)
{
    int ticks;
    int factor;
    int ease_x;
    int ease_y;
    int x;
    int y;
    s16 dx;
    s16 dy;

    if (s_cursor->state->current_state == CURSOR_PARKED)
        return;
    if (s_cursor->mode == CURSOR_MODE_SETTINGS)
        return;
    if (s_cursor->mode != CURSOR_MODE_CONFIRM) {
        if (message_window_is_open() != 0)
            return;
    }
    ease_x = 0;
    ease_y = 0;
    ticks = s_cursor->state->state_ticks;
    cursor_get_mode_offset(s_cursor->mode, &dx, &dy);

    {
        Ov007Sprite* q = g_menu_work->item_views[s_cursor->state->current_state]->sprite;
        x = dx + (q->screen_x >> 12);
        y = dy + (q->screen_y >> 12);
    }
    if (ticks <= CURSOR_NUDGE_FRAMES) {
        factor = progress_ratio(ticks, CURSOR_NUDGE_FRAMES);
        factor = FX32_CONST(1.0) - factor;
        ease_x = -s_cursor->nudge_x * factor * CURSOR_NUDGE_PIXELS;
        ease_y = -s_cursor->nudge_y * factor * CURSOR_NUDGE_PIXELS;
    }
    s_cursor->sprite->screen_x = ease_x + (x << 12);
    s_cursor->sprite->screen_y = ease_y + (y << 12);
    s_cursor->sprite->place_in_world(g_menu_work->cameras[1]);
    s_cursor->sprite->Draw();
}

Ov007MenuState* cursor_get_state(void)
{
    return s_cursor->state;
}

unsigned char g_cursor_mode_shadow_polygon_ids[8] = {
    22, 22, 20, 32, 32, 29, 0, 0,
};
unsigned char g_cursor_mode_textures[8] = {
    6, 6, 6, 2, 2, 2, 0, 0,
};
unsigned char g_cursor_mode_tex_coords[12] = {
    0x50, 0x70, 0x68, 0x70, 0x0, 0x0, 0xd8, 0x0, 0xd8, 0x0, 0xf0, 0x0,
};
unsigned char g_cursor_mode_sizes[12] = {
    24, 16, 24, 16, 24, 16, 24, 16, 24, 16, 16, 16,
};
short g_cursor_mode_shadow_offsets[12] = {
    6, -20, 20, -8, 100, 100, 6, -20, 6, -20, 6, -18,
};
