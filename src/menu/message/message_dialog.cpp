#pragma defer_codegen off
#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "menu/message/message_screen.h"
#include "game/game_mode.h"
#include "menu/message/message_text_bank.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/save/save_file.h"
#include "nitro/pad/pad_key_masks.h"
#include "audio/sound_player.h"

extern "C" {
extern u8 g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern u8 g_msg_box_win_top;
extern u8 g_msg_box_left;
extern u8 g_msg_box_win_left;
extern u8 g_msg_line_indent;
extern u8 g_msg_box_open;
extern u8 g_msg_dialogue_active;
extern u8 g_msg_draw_on_sub_bg0;
extern u8 g_msg_script_close_request;
extern u8 g_msg_closing;
extern u8 g_msg_bg2_next_tile;
extern u8 g_msg_pen_x_in_tile;
extern u8 g_msg_open_anim_step;
extern u8 g_msg_choice_result;

extern u8 g_msg_choice_line;

extern u8 g_msg_choice_index;
extern u8 g_msg_drawing_credits;
extern u8 g_msg_choice_mode;
extern u8 g_loaded_font_kind;
extern u8 g_msg_page_scrolls;
extern u8 g_msg_scroll_step;
extern u8 g_msg_char_count;
extern u8 g_msg_line_tiles;
extern u8 g_msg_state_after_open;
extern u8 g_msg_line_width;
extern u8 g_msg_line_index;
extern u8 g_msg_append_to_line;
extern u8 g_msg_state;
extern u8 g_msg_drawn_lines;
extern u8 g_msg_box_style;
extern u8 g_msg_box_center_y;
extern u8 g_msg_box_top;
extern u8 g_msg_box_center_x;
extern s16 g_msg_choice_touch_anchor_y;
extern s16 g_msg_choice_touch_drag_y;
extern u16 g_msg_credit_line_tile;

extern u8 g_msg_choice_positions[];
extern u8* g_current_msg_entry;
extern u8* g_msg_text_cursor;
extern void* g_msg_font_work_buffer;
extern int g_msg_text_code_index;
extern int g_msg_glyph_count;
extern u8 g_msg_char_widths[];
extern int g_msg_glyph_buffer[];
extern s32 g_frame_step;
u16 s_decimal_place_values[4] = { 100, 10, 1, 0 };
u8 s_star_glyph_pairs[8] = { 242, 244, 246, 248, 250, 252, 254, 0 };

void (*g_msg_gen_text_funcs[3])(void) = {
    (void (*)(void))&DialogMessage::add_number,
    (void (*)(void))&DialogMessage::add_choice,
    (void (*)(void))&DialogMessage::add_char_pair,
};
u8 s_digit_glyphs[12] __attribute__((aligned(4))) = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0 };

int s_glyph_row_low_masks[8] = {
    0x00000000, 0x0000000f, 0x000000ff, 0x00000fff, 0x0000ffff, 0x000fffff, 0x00ffffff, 0x0fffffff,
};
int s_glyph_row_high_masks[8] = {
    0xffffffff, 0xfffffff0, 0xffffff00, 0xfffff000, 0xffff0000, 0xfff00000, 0xff000000, 0xf0000000,
};
int s_text_color_masks[8] = {
    0xffffffff, 0xdddddddd, 0xbbbbbbbb, 0x99999999, 0x77777777, 0x55555555, 0x33333333, 0x11111111,
};
extern u8 s_small_font_glyph_widths[];
extern u8 s_large_font_glyph_widths[];
extern u32 g_next_actor_update_mask;
extern u8 g_game_mode;
extern PadInputState g_controller_inputs[];
extern u16 g_pad_data_pressed[];
extern s32 g_global_timer;
extern struct OamEntry g_message_wait_marker_tinted;
extern struct OamEntry g_message_wait_marker;
extern struct OamEntry g_message_choice_cursor;
extern struct OamEntry g_message_choice_cursor_blink;
extern int is_button_input_valid(void);
}
extern u8 count_stars(void);
extern int num_rabbits_caught(void);

struct OamEntry;
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "audio/sound_ids.h"

static inline int is_castle_fall_cutscene_running(void)
{
    return g_game_mode == GAME_MODE_CASTLE_FALL;
}

void DialogMessage::end_talk()
{
    Audio::change_music_volume(SOUND_VOLUME_MAX, MSG_MUSIC_RESTORE_RATE);
    g_msg_dialogue_active = 0;
}

void DialogMessage::prepare_talk()
{
    Audio::change_music_volume(MSG_TALK_MUSIC_VOLUME, MSG_MUSIC_DUCK_RATE);
    g_msg_dialogue_active = 1;
}

void DialogMessage::add_choice()
{
    struct TextCommand {
        u8 bytes[8];
    };
    struct TextCommand* p = (struct TextCommand*)g_msg_text_cursor;
    u16 v = p->bytes[4] | (p->bytes[3] << 8);
    u8 idx;
    switch (v) {
        case 0:
            g_msg_choice_line = g_msg_line_index;
            break;
        case 1:
            idx = g_msg_choice_index;
            g_msg_choice_index = idx + 1;
            g_msg_choice_positions[idx] = g_msg_line_width;
            add_char(MSG_CHAR_SPACER);
            g_msg_choice_mode = MSG_CHOICE_MODE_ROW;
            break;
        case MSG_CHOICE_MODE_TOUCH_DRAG:
            idx = g_msg_choice_index;
            g_msg_choice_index = idx + 1;
            g_msg_choice_positions[idx] = g_msg_line_index;
            add_char(MSG_CHAR_SPACER);
            g_msg_choice_mode = MSG_CHOICE_MODE_TOUCH_DRAG;
            break;
        case MSG_CHOICE_MODE_COLUMN:
            idx = g_msg_choice_index;
            g_msg_choice_index = idx + 1;
            g_msg_choice_positions[idx] = g_msg_line_index;
            add_char(MSG_CHAR_SPACER);
            g_msg_choice_mode = MSG_CHOICE_MODE_COLUMN;
            break;
    }
}

void DialogMessage::add_number(void)
{
    struct MsgTextChar {
        u8 escape;
        u8 length;
        u8 command;
        u8 index_hi;
        u8 index_lo;
        u8 mode;
        u8 base;
    };

    struct MsgTextChar* state = (struct MsgTextChar*)g_msg_text_cursor;
    u16 idx = state->index_lo | (state->index_hi << 8);
    switch (idx) {
        case 0: {
            u8 mode = state->mode;
            u8 number = 0;
            int leading = 0;
            u8 base = state->base;
            int i;
            switch (mode) {
                case MSG_NUMBER_STARS_LEFT:
                    number = base - count_stars();
                    break;
                case MSG_NUMBER_RABBITS_CAUGHT:
                    number = num_rabbits_caught();
                    break;
                case MSG_NUMBER_GLOWING_RABBITS_LEFT:
                    number = base - SaveImage::num_glowing_rabbits_found();
                    break;
            }
            for (i = 0; i < MSG_NUMBER_DIGITS; i++) {
                int q = number / s_decimal_place_values[i];
                if (q != 0 || leading != 0 || i == MSG_NUMBER_DIGITS - 1) {
                    DialogMessage::add_char(s_digit_glyphs[q]);
                    leading = 1;
                }
                number = number % s_decimal_place_values[i];
            }
            break;
        }
        case 1:
            break;
    }
}

void DialogMessage::add_char_pair()
{
    struct MsgTextChar {
        u8 escape;
        u8 length;
        u8 command;
        u8 index_hi;
        u8 index_lo;
    };
    struct MsgTextChar* state = (struct MsgTextChar*)g_msg_text_cursor;
    u16 idx = state->index_lo | (state->index_hi << 8);
    add_char(s_star_glyph_pairs[idx]);
    add_char((u8)(s_star_glyph_pairs[idx] + 1));
}

void DialogMessage::scroll_text(void)
{
    int n;
    int i;
    int j;
    u32* p;

    if (g_loaded_font_kind != MSG_FONT_KIND_MAIN_BG3) {
        p = (u32*)((u32)G2S_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET);
    } else {
        p = (u32*)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);
    }

    for (i = 0; i < ((TextEntry*)g_current_msg_entry)->line_count * 2; i++) {
        for (j = 0; j < g_msg_line_tiles; j++) {
            MI_CpuCopy32(p + MSG_SCROLL_ROWS, p, MSG_SCROLL_ROWS * sizeof(u32));
            if (i == ((TextEntry*)g_current_msg_entry)->line_count * 2 - 1) {
                p[MSG_SCROLL_ROWS + 0] = 0;
                p[MSG_SCROLL_ROWS + 1] = 0;
                p[MSG_SCROLL_ROWS + 2] = 0;
                p[MSG_SCROLL_ROWS + 3] = 0;
            } else {
                MI_CpuCopy32(
                        p + g_msg_line_tiles * MSG_TILE_WORDS,
                        p + MSG_SCROLL_ROWS,
                        MSG_SCROLL_ROWS * sizeof(u32)
                );
            }
            p += MSG_TILE_WORDS;
        }
    }

    n = ((TextEntry*)g_current_msg_entry)->line_count * 2;
    if (g_loaded_font_kind != MSG_FONT_KIND_MAIN_BG3) {
        p = (u32*)((u32)G2S_GetBG1CharPtr() + ((g_msg_line_tiles * (n - 1) + MSG_GLYPH_FIRST_TILE) << 5)
                   + MSG_SCROLL_ROWS * sizeof(u32));
    } else {
        p = (u32*)((int)G2_GetBG3CharPtr() + ((g_msg_line_tiles * (n - 1) + MSG_GLYPH_FIRST_TILE) << 5)
                   + MSG_SCROLL_ROWS * sizeof(u32));
    }

    {
        int cnt = g_msg_char_count;
        int k;
        u8 pos = g_msg_line_indent;

        k = 0;
        if (cnt > 0) {
            int base = g_msg_scroll_step;
            u8* widths = g_msg_char_widths;

            do {
                u8 bit = pos & MSG_TILE_PX_MASK;
                int word = (u32)pos >> 3;
                u32* q = &p[word << 3];
                int* mask = &s_glyph_row_high_masks[bit];

                p[word << 3] |= *mask & ((u32*)g_msg_glyph_buffer)[base];
                q[1] |= *mask & ((u32*)g_msg_glyph_buffer)[base + 1];
                q[2] |= *mask & ((u32*)g_msg_glyph_buffer)[base + 2];
                q[3] |= *mask & ((u32*)g_msg_glyph_buffer)[base + 3];

                if (bit != 0) {
                    int* omask = &s_glyph_row_low_masks[bit];

                    q[8] = ((u32*)g_msg_glyph_buffer)[base] & *omask;
                    q[9] = ((u32*)g_msg_glyph_buffer)[base + 1] & *omask;
                    q[10] = ((u32*)g_msg_glyph_buffer)[base + 2] & *omask;
                    q[11] = ((u32*)g_msg_glyph_buffer)[base + 3] & *omask;
                }

                pos = (u8)(pos + *widths);
                base += MSG_GLYPH_HEIGHT;
                widths++;
                k++;
            } while (k < cnt);
        }
    }

    g_msg_scroll_step += MSG_SCROLL_ROWS - 1;
}

void DialogMessage::draw_glyph_run(int mode)
{
    int base;
    int opcode;
    unsigned int acc;
    int size;
    int start_row;
    int r4addr;
    unsigned char* cursor;
    acc = g_msg_line_indent;
    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    start_row = 0;
    size = MSG_TILE_PAIR_BYTES;
    for (;;) {
        cursor = g_msg_text_cursor;
        opcode = *cursor;
        switch (opcode) {
            case MSG_CODE_LINE_END:
                return;
            case MSG_CODE_ESCAPE:
                g_msg_text_cursor = cursor + cursor[1];
                continue;
            case MSG_CODE_END:
                return;
        }
        if (mode != 0) {
            r4addr = (int)G2_GetBG2CharPtr()
                    + (((g_msg_bg2_next_tile + MSG_GLYPH_SECOND_BLOCK_TILE) + (acc >> 3)) << 5);
        } else {
            r4addr = (u32)G2S_GetBG0CharPtr()
                    + (((g_msg_line_tiles + MSG_GLYPH_FIRST_TILE) + (acc >> 3)) << 5);
        }
        if ((acc & MSG_LARGE_FONT_COL_MASK) == 0) {
            int lo2 = opcode & MSG_LARGE_FONT_COL_MASK;
            int hi2 = opcode & MSG_LARGE_FONT_ROW_MASK;
            int w;
            MI_CpuCopy32((void*)(base + (((lo2 << 1) + (hi2 << 2)) << 5)), (void*)r4addr, size);
            w = MSG_PX_TO_TILES(g_msg_line_width);
            MI_CpuCopy32(
                    (void*)(base + ((lo2 + ((hi2 << 1) + MSG_FONT_SHEET_COLUMNS / 2)) << 6)),
                    (void*)(r4addr + (w << 5)),
                    size
            );
        } else {
            int lo;
            int hi;
            int r8addr;
            int sh;
            int r7addr;
            int i;
            int row;
            short rem;
            short value;
            int w8;
            int inv;
            int lshift;
            int rshift;
            lo = opcode & MSG_LARGE_FONT_COL_MASK;
            hi = opcode & MSG_LARGE_FONT_ROW_MASK;
            r8addr = base + (((lo << 1) + (hi << 2)) << 5);
            sh = acc & MSG_TILE_PX_MASK;
            value = (short)(int)s_large_font_glyph_widths[opcode];
            row = start_row;
            w8 = (MSG_PX_TO_TILES(g_msg_line_width)) << 3;
            r7addr = r8addr + MSG_TILE_BYTES;
            lshift = sh << 2;
            inv = MSG_TILE_PX - sh;
            rshift = inv << 2;
            for (; row < MSG_GLYPH_HEIGHT; row++) {
                i = (row >> 3) * w8 + (row & MSG_TILE_PX_MASK);
                ((int*)r4addr)[i] |= *(int*)r8addr << lshift;
                rem = value;
                rem -= inv;
                if (rem > 0) {
                    (((int*)r4addr) + i)[MSG_TILE_WORDS]
                            = (*(unsigned int*)r8addr >> rshift) | (*(int*)r7addr << lshift);
                    rem = rem - MSG_TILE_PX;
                }
                if (rem > 0)
                    *(int*)((char*)r4addr + (i << 2) + MSG_TILE_PAIR_BYTES)
                            = *(unsigned int*)r7addr >> rshift;
                r8addr += sizeof(int);
                r7addr += sizeof(int);
                if (row == MSG_TILE_PX_MASK) {
                    r8addr += MSG_FONT_SHEET_COLUMNS * MSG_TILE_BYTES - MSG_TILE_BYTES;
                    r7addr += MSG_FONT_SHEET_COLUMNS * MSG_TILE_BYTES - MSG_TILE_BYTES;
                }
            }
        }
        acc = (u8)(acc + s_large_font_glyph_widths[opcode]);
        g_msg_text_cursor = g_msg_text_cursor + 1;
    }
}

#pragma push

#pragma opt_common_subs off
void DialogMessage::draw_line(int a0)
{
    int start;
    int* sl;
    int j;
    u32 sb;
    int i;
    int off;
    u8 n;
    int step;

    if (g_msg_draw_on_sub_bg0 != 0) {
        sl = (int*)((u32)G2S_GetBG0CharPtr()
                    + ((g_msg_drawn_lines * g_msg_line_tiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else if (g_msg_drawing_credits != 0) {
        sl = (int*)((u32)G2S_GetBG0CharPtr() + (g_msg_credit_line_tile << 5));
    } else if (g_loaded_font_kind == MSG_FONT_KIND_MAIN_BG1) {
        sl = (int*)(((char*)G2_GetBG1CharPtr())
                    + ((g_msg_drawn_lines * g_msg_line_tiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else if (g_loaded_font_kind == MSG_FONT_KIND_SUB_BG1) {
        sl = (int*)(((char*)G2S_GetBG1CharPtr())
                    + ((g_msg_drawn_lines * g_msg_line_tiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else {
        sl = (int*)(((char*)G2_GetBG3CharPtr())
                    + ((g_msg_drawn_lines * g_msg_line_tiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    }

    start = g_msg_line_indent;
    n = g_msg_char_count;
    step = (a0 - 1) << 5;

    sb = (u32)(((long long)(int)start));
    for (j = 0; j < MSG_GLYPH_HEIGHT; j++) {
        for (i = 0; i < n; i++) {
            int blk = sb >> 3;
            u8 col = sb & MSG_TILE_PX_MASK;
            int row = blk * 8;
            sl[row] = sl[row] | (s_glyph_row_high_masks[col] & g_msg_glyph_buffer[j + i * MSG_GLYPH_HEIGHT]);
            if (col != 0) {
                (sl + row)[MSG_TILE_WORDS]
                        = s_glyph_row_low_masks[col] & g_msg_glyph_buffer[j + i * MSG_GLYPH_HEIGHT];
            }
            sb = (u8)(sb + g_msg_char_widths[i]);
        }
        sl++;
        if (j == MSG_TILE_PX_MASK) {
            sl = (int*)(((char*)sl) + step);
        }
        sb = start;
    }

    g_msg_drawn_lines = g_msg_drawn_lines + 1;
}
#pragma pop

void DialogMessage::add_char(u8 c)
{
    int i;
    int* ip;
    unsigned int word;
    unsigned int masked;
    int mask;
    int sh;

    if (g_loaded_font_kind == MSG_FONT_KIND_MAIN_BG1)
        ip = (int*)((char*)g_msg_font_work_buffer
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    else if (g_loaded_font_kind == MSG_FONT_KIND_SUB_BG1)
        ip = (int*)((char*)G2S_GetBG1CharPtr()
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    else
        ip = (int*)((char*)G2_GetBG3CharPtr()
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));

    mask = s_text_color_masks[g_msg_box_style];
    sh = g_msg_pen_x_in_tile;
    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        word = *ip++;
        masked = word & mask;
        if (sh != 0) {
            masked = (masked >> ((MSG_TILE_PX - sh) << 2)) | (masked << (sh << 2));
            g_msg_glyph_buffer[g_msg_glyph_count] = masked;
        } else {
            g_msg_glyph_buffer[g_msg_glyph_count] = masked;
        }
        if (i == MSG_TILE_PX_MASK)
            ip += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
        g_msg_glyph_count = g_msg_glyph_count + 1;
    }

    {
        unsigned char width = s_small_font_glyph_widths[c];
        int b = g_msg_line_width;
        int d = g_msg_pen_x_in_tile;
        g_msg_pen_x_in_tile = (d + width) & MSG_TILE_PX_MASK;
        g_msg_char_widths[g_msg_char_count] = width;
        g_msg_line_width = b + width;
        g_msg_char_count = g_msg_char_count + 1;
    }
}

void DialogMessage::measure_line(int mode)
{
    int i;
    u8* p = g_msg_text_cursor;
    g_msg_char_count = 0;
    g_msg_line_width = 0;
    i = 0;
    for (;;) {
        u8 v = p[i];
        i++;
        switch (v) {
            case MSG_CODE_END:
                g_msg_state = MSG_STATE_WAIT_CLOSE;
                return;
            case MSG_CODE_LINE_END:
                g_msg_state = MSG_STATE_DRAW_LINE;
                return;
            case MSG_CODE_ESCAPE:
                break;
            default:
                if (mode == 0)
                    g_msg_line_width = g_msg_line_width + s_small_font_glyph_widths[v];
                else
                    g_msg_line_width = g_msg_line_width + s_large_font_glyph_widths[v];
                g_msg_char_count = g_msg_char_count + 1;
                break;
        }
    }
}

void DialogMessage::layout_line()
{
    int added = 0;

    g_msg_pen_x_in_tile = g_msg_line_indent & MSG_TILE_PX_MASK;
    if (g_msg_append_to_line == 0) {
        volatile int fill = 0;
        g_msg_glyph_count = 0;
        g_msg_char_count = 0;
        g_msg_line_width = 0;
        MI_CpuFill32(g_msg_glyph_buffer, fill, MSG_GLYPH_BUFFER_BYTES);
    }

    while (1) {
        u8* cur;
        u8 c;
        cur = g_msg_text_cursor;
        c = *cur;
        switch (c) {
            case MSG_CODE_END:
                if (added != 0) {
                    if (g_msg_page_scrolls == 0) {
                        g_msg_state = MSG_STATE_DRAW_LINE;
                    } else {
                        g_msg_state = MSG_STATE_SCROLL;
                        g_msg_scroll_step = 0;
                    }
                    g_msg_line_index = g_msg_line_index + 1;
                } else {
                    if (g_msg_page_scrolls != 0) {
                        u8* p = g_current_msg_entry;
                        u8 v = g_msg_line_index;
                        if (v < ((TextEntry*)p)->line_count) {
                            g_msg_line_index = v + 1;
                            g_msg_scroll_step = 0;
                            g_msg_state = MSG_STATE_SCROLL;
                        } else {
                            u8 m = g_msg_choice_mode;
                            if (m == MSG_CHOICE_MODE_ROW) {
                                g_msg_state = MSG_STATE_CHOICE_ROW;
                                g_msg_choice_index = 0;
                            } else if (m == MSG_CHOICE_MODE_TOUCH_DRAG) {
                                g_msg_state = MSG_STATE_CHOICE_TOUCH_DRAG;
                                g_msg_choice_index = 0;
                            } else if (m == MSG_CHOICE_MODE_COLUMN) {
                                g_msg_state = MSG_STATE_CHOICE_COLUMN;
                                g_msg_choice_index = 0;
                            } else {
                                g_msg_state = MSG_STATE_WAIT_CLOSE;
                            }
                        }
                    } else {
                        u8 m = g_msg_choice_mode;
                        if (m == MSG_CHOICE_MODE_ROW) {
                            g_msg_state = MSG_STATE_CHOICE_ROW;
                            g_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_TOUCH_DRAG) {
                            g_msg_state = MSG_STATE_CHOICE_TOUCH_DRAG;
                            g_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_COLUMN) {
                            g_msg_state = MSG_STATE_CHOICE_COLUMN;
                            g_msg_choice_index = 0;
                        } else {
                            g_msg_state = MSG_STATE_WAIT_CLOSE;
                        }
                    }
                }
                return;

            case MSG_CODE_ESCAPE: {
                u8 idx = cur[2];
                g_msg_text_code_index = idx;
                (g_msg_gen_text_funcs + idx)[-1]();
                g_msg_text_cursor = g_msg_text_cursor + g_msg_text_cursor[1];
                continue;
            }

            case MSG_CODE_LINE_END:
                if (g_msg_page_scrolls != 0) {
                    u8* p = g_current_msg_entry;
                    u8 v = g_msg_line_index;
                    if (v != ((TextEntry*)p)->line_count) {
                        g_msg_line_index = v + 1;
                        g_msg_state = MSG_STATE_SCROLL;
                        g_msg_scroll_step = 0;
                        if (g_msg_line_index != ((TextEntry*)p)->line_count) {
                            g_msg_text_cursor = cur + 1;
                        }
                        return;
                    }
                    g_msg_state = MSG_STATE_WAIT_PAGE;
                    return;
                } else {
                    u8* p = g_current_msg_entry;
                    u8 v = g_msg_line_index;
                    if (v != ((TextEntry*)p)->line_count) {
                        g_msg_line_index = v + 1;
                        if (g_msg_line_index != ((TextEntry*)p)->line_count) {
                            g_msg_text_cursor = cur + 1;
                        }
                        g_msg_state = MSG_STATE_DRAW_LINE;
                        return;
                    }
                    g_msg_state = MSG_STATE_WAIT_PAGE;
                    return;
                }

            default:
                add_char(c);
                added = 1;
                g_msg_text_cursor = g_msg_text_cursor + 1;
        }
    }
}

int DialogMessage::update_window()
{
    if (g_msg_closing == 0) {
        if (g_msg_box_win_left > g_msg_box_left || g_msg_box_win_top > g_msg_box_top) {
            int t;
            s16 v;
            int mask;

            g_msg_open_anim_step++;
            t = g_msg_open_anim_step * (g_msg_box_center_x - g_msg_box_left + 1);
            t = g_msg_box_center_x - t / 8;
            v = t;
            if (v < 0)
                g_msg_box_win_left = 0;
            else
                g_msg_box_win_left = t;
            t = g_msg_open_anim_step * (g_msg_box_center_y - g_msg_box_top + 1);
            g_msg_box_win_top = g_msg_box_center_y - t / 8;
            mask = 0;
            if (g_msg_box_win_left <= g_msg_box_left) {
                g_msg_box_win_left = g_msg_box_left;
                mask = MSG_OPEN_LEFT_ARRIVED;
            }
            if (g_msg_box_win_top <= g_msg_box_top) {
                mask |= MSG_OPEN_TOP_ARRIVED;
                g_msg_box_win_top = g_msg_box_top;
            }
            if (mask == (MSG_OPEN_LEFT_ARRIVED | MSG_OPEN_TOP_ARRIVED))
                g_msg_state = g_msg_state_after_open;

            if (g_loaded_font_kind != MSG_FONT_KIND_MAIN_BG3) {
                G2S_SetWnd0Position(
                        g_msg_box_win_left,
                        g_msg_box_win_top,
                        g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
                        g_msg_box_center_y * 2 - g_msg_box_win_top + 1
                );
            } else {
                G2_SetWnd0Position(
                        g_msg_box_win_left,
                        g_msg_box_win_top,
                        g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
                        g_msg_box_center_y * 2 - g_msg_box_win_top + 1
                );
            }
            return 0;
        }
        return 1;
    }

    if (g_msg_box_win_left < g_msg_box_center_x && g_msg_box_win_top < g_msg_box_center_y) {
        int t;
        int t2;

        g_msg_open_anim_step--;
        t = g_msg_open_anim_step * (g_msg_box_center_x - g_msg_box_left + 1);
        t2 = g_msg_open_anim_step * (g_msg_box_center_y - g_msg_box_top + 1);
        g_msg_box_win_left = g_msg_box_center_x - t / 8;
        g_msg_box_win_top = g_msg_box_center_y - t2 / 8;
        g_msg_box_win_left += MSG_BOX_CLOSE_STEP_X;
        g_msg_box_win_top += MSG_BOX_CLOSE_STEP_Y;
        if (g_msg_box_win_left >= g_msg_box_center_x)
            g_msg_box_win_left = g_msg_box_center_x;
        if (g_msg_box_win_top >= g_msg_box_center_y)
            g_msg_box_win_top = g_msg_box_center_y;

        if (g_loaded_font_kind != MSG_FONT_KIND_MAIN_BG3) {
            G2S_SetWnd0Position(
                    g_msg_box_win_left,
                    g_msg_box_win_top,
                    g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
                    g_msg_box_center_y * 2 - g_msg_box_win_top + 1
            );
        } else {
            G2_SetWnd0Position(
                    g_msg_box_win_left,
                    g_msg_box_win_top,
                    g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
                    g_msg_box_center_y * 2 - g_msg_box_win_top + 1
            );
        }
        return 0;
    }

    g_next_actor_update_mask &= ~0x80000000u;
    if (should_lower_music() != 0) {
        Audio::change_music_volume(SOUND_VOLUME_MAX, MSG_MUSIC_RESTORE_RATE);
    }
    g_msg_box_open = 0;
    g_msg_closing = 0;
    if (g_loaded_font_kind != MSG_FONT_KIND_MAIN_BG3) {
        g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
        GXS_SetVisiblePlane(g_sub_screen_layers);
        G2S_BlendNone();
        G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
        G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
        GX_SetVisiblePlane(g_main_screen_layers);
        G2_BlendNone();
        G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    return 0;
}

void DialogMessage::refresh_frame()
{
    switch (g_msg_state) {
        case MSG_STATE_LAYOUT: {
            if (!is_castle_fall_cutscene_running()) {
                g_msg_line_indent = 0;
            } else {
                measure_line(0);
                g_msg_line_indent
                        = (u8)((((TextEntry*)g_current_msg_entry)->width - g_msg_line_width) >> 1);
            }
            layout_line();
            return;
        }
        case MSG_STATE_DRAW_LINE: {
            draw_line(g_msg_line_tiles);
            g_msg_state = MSG_STATE_LAYOUT;
            return;
        }
        case MSG_STATE_SCROLL: {
            g_msg_line_indent = 0;
            scroll_text();
            g_msg_scroll_step += 1;
            if (g_msg_scroll_step != MSG_GLYPH_HEIGHT) {
                return;
            }
            g_msg_state = MSG_STATE_LAYOUT;
            g_msg_line_indent = 0;
            layout_line();
            return;
        }
        case MSG_STATE_CHOICE_ROW: {
            s16 t;
            if (is_button_input_valid() != 0) {
                g_msg_choice_result = g_msg_choice_index + 1;
                g_msg_closing = 1;
                return;
            }
            t = g_controller_inputs[g_active_player_slot].nx;
            if (t > MSG_STICK_THRESHOLD) {
                if (g_msg_choice_index == 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                }
                g_msg_choice_index = 1;
            } else if (t < -MSG_STICK_THRESHOLD) {
                if (g_msg_choice_index != 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                }
                g_msg_choice_index = 0;
            } else if (g_save_block.file.controller_mode == 0
                       && (*(u16*)((u8*)g_pad_data_pressed + g_active_player_slot * 4)
                           & (PAD_KEY_RIGHT | PAD_KEY_LEFT))) {
                g_msg_choice_index ^= 1;
                sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
            }
            {
                int cursor_x
                        = g_msg_choice_positions[g_msg_choice_index] + g_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_msg_box_top + (g_msg_choice_line * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
                if (g_global_timer & (MSG_CURSOR_BLINK_FRAMES / g_frame_step)) {
                    g_oam::render(
                            0,
                            &g_message_choice_cursor_blink,
                            cursor_x,
                            cursor_y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                } else {
                    g_oam::render(
                            0, &g_message_choice_cursor, cursor_x, cursor_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
                    );
                }
                return;
            }
        }
        case MSG_STATE_CHOICE_COLUMN: {
            s16 t;
            if (is_button_input_valid() != 0) {
                g_msg_choice_result = g_msg_choice_index + 1;
                g_msg_closing = 1;
                return;
            }
            t = g_controller_inputs[g_active_player_slot].ny;
            if (t > MSG_STICK_THRESHOLD) {
                if (g_msg_choice_index == 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                }
                g_msg_choice_index = 1;
            } else if (t < -MSG_STICK_THRESHOLD) {
                if (g_msg_choice_index != 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                }
                g_msg_choice_index = 0;
            } else if (g_save_block.file.controller_mode == 0
                       && (*(u16*)((u8*)g_pad_data_pressed + g_active_player_slot * 4)
                           & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                g_msg_choice_index ^= 1;
                sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
            }
            {
                int cursor_x = g_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_msg_box_top
                        + (g_msg_choice_positions[g_msg_choice_index] * MSG_CHOICE_LINE_PX)
                        + MSG_CURSOR_OFFSET_Y;
                if (g_global_timer & (MSG_CURSOR_BLINK_FRAMES / g_frame_step)) {
                    g_oam::render(
                            0,
                            &g_message_choice_cursor_blink,
                            cursor_x,
                            cursor_y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                } else {
                    g_oam::render(
                            0, &g_message_choice_cursor, cursor_x, cursor_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
                    );
                }
                return;
            }
        }
        case MSG_STATE_CHOICE_TOUCH_DRAG: {
            int touch_began;
            int idx;
            u8 touch_held;
            if (is_button_input_valid() != 0) {
                g_msg_choice_result = g_msg_choice_index + 1;
                g_msg_closing = 1;
                return;
            }
            idx = g_active_player_slot;

            touch_began = 0;
            touch_held = g_touch_info[idx].held;
            if (touch_held != 0 && g_touch_info[idx].edge != 0)
                touch_began = 1;
            if (touch_began != 0) {
                g_msg_choice_touch_anchor_y = g_touch_info[idx].y;
                g_msg_choice_touch_anchor_y -= (s16)(g_msg_choice_index * MSG_TOUCH_STEP_PX);
            } else if (touch_held != 0) {
                s16 debval = g_touch_info[idx].y;
                g_msg_choice_touch_drag_y = debval - g_msg_choice_touch_anchor_y;
                if (g_msg_choice_touch_drag_y > MSG_TOUCH_DRAG_MAX) {
                    g_msg_choice_touch_drag_y = MSG_TOUCH_DRAG_MAX;
                    g_msg_choice_touch_anchor_y = debval - MSG_TOUCH_DRAG_MAX;
                } else if (g_msg_choice_touch_drag_y < 0) {
                    g_msg_choice_touch_drag_y = 0;
                    g_msg_choice_touch_anchor_y = debval;
                }
                switch (g_msg_choice_index) {
                    case 0:
                        if (g_msg_choice_touch_drag_y > 0 && g_msg_choice_touch_drag_y >= MSG_TOUCH_STEP_PX) {
                            g_msg_choice_index += 1;
                            sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                        }
                        break;
                    case 1:
                        if (g_msg_choice_touch_drag_y > 0) {
                            if (g_msg_choice_touch_drag_y >= MSG_TOUCH_DRAG_MAX) {
                                g_msg_choice_index += 1;
                                sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                            } else if (g_msg_choice_touch_drag_y <= 6) {
                                g_msg_choice_index -= 1;
                                sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                            }
                        }
                        break;
                    case 2:
                        if (g_msg_choice_touch_drag_y > 0 && g_msg_choice_touch_drag_y <= 14) {
                            g_msg_choice_index -= 1;
                            sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                        }
                        break;
                }
            } else if (g_save_block.file.controller_mode == 0) {
                u16 mask = g_pad_data_pressed[idx * 2];
                if (mask & (PAD_KEY_UP | PAD_KEY_DOWN)) {
                    u8 target = (mask & PAD_KEY_UP) ? 0 : 2;
                    if (g_msg_choice_index != target) {
                        if (target != 0) {
                            g_msg_choice_index += 1;
                        } else {
                            g_msg_choice_index -= 1;
                        }
                        sound_play_bank2_2_d(NCS_SE_SYS_MENU_CURSOR);
                    }
                }
            }
            {
                int cursor_x = g_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_msg_box_top
                        + (g_msg_choice_positions[g_msg_choice_index] * MSG_CHOICE_LINE_PX)
                        + MSG_CURSOR_OFFSET_Y;
                if (g_global_timer & (MSG_CURSOR_BLINK_FRAMES / g_frame_step)) {
                    g_oam::render(
                            0,
                            &g_message_choice_cursor_blink,
                            cursor_x,
                            cursor_y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                } else {
                    g_oam::render(
                            0, &g_message_choice_cursor, cursor_x, cursor_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
                    );
                }
                return;
            }
        }
        case MSG_STATE_WAIT_PAGE: {
            if (((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) && !is_castle_fall_cutscene_running()
                 && is_button_input_valid() != 0)
                || g_msg_script_close_request != 0) {
                g_msg_text_cursor += 1;
                g_msg_page_scrolls = 1;
                g_msg_line_index = 0;
                g_msg_script_close_request = 0;
                g_msg_state = MSG_STATE_LAYOUT;
                sound_play_bank2_2_d(NCS_SE_SYS_MESSAGEPASS);
            }
            if (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)) {
                return;
            }
            {
                int marker_x = ((g_msg_box_center_x * 2) - MSG_WAIT_MARKER_INSET_X) - g_msg_box_left;
                int marker_y = ((g_msg_box_center_y * 2) + MSG_WAIT_MARKER_OFFSET_Y) - g_msg_box_top;
                if (!(g_global_timer & (MSG_CURSOR_BLINK_FRAMES / g_frame_step))) {
                    return;
                }
                if (g_msg_box_style != 0) {
                    g_oam::render(
                            0,
                            &g_message_wait_marker_tinted,
                            marker_x,
                            marker_y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                } else {
                    g_oam::render(
                            0, &g_message_wait_marker, marker_x, marker_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
                    );
                }
                return;
            }
        }
        case MSG_STATE_WAIT_CLOSE: {
            if (((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) && !is_castle_fall_cutscene_running()
                 && is_button_input_valid() != 0)
                || g_msg_script_close_request != 0) {
                g_msg_closing = 1;
                g_msg_script_close_request = 0;
                g_msg_state = MSG_STATE_CLOSED;
                if (is_castle_fall_cutscene_running()) {
                    return;
                }
                if (g_msg_box_style != 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_KANBAN_CLOSE);
                    return;
                }
                sound_play_bank2_2_d(NCS_SE_SYS_WIN_CLOSE);
            }
            return;
        }
    }
}
