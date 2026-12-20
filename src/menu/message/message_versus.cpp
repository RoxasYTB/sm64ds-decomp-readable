#pragma defer_codegen off
#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/save/save_file.h"
#include "menu/message/message_screen.h"
#include "menu/message/message_text_bank.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/mb/mb_internal_views.h"
#include "menu/message/language_ids.h"
#include "nitro/pad/pad_key_masks.h"

struct OamEntry;

extern "C" {
u8 g_vs_msg_box_left;
u8 g_vs_msg_scroll_step;
u8 g_vs_msg_box_win_top;
u8 g_vs_msg_line_tiles;
u8 g_vs_msg_line_indent;
u8 g_vs_msg_choice_line;
u8 g_vs_name_player_slot;
u8 g_vs_msg_line_width;
u8 g_vs_msg_box_win_left;
u8 g_vs_msg_append_to_line;
u8 g_vs_msg_draw_on_sub_bg0;
u8 g_vs_msg_choice_result;
u8 g_vs_msg_box_open;
u8 g_vs_player_name_length;
u8 g_vs_msg_choice_mode;
u8 g_vs_loaded_font_kind;
u8 g_vs_msg_open_anim_step;
u8 g_vs_msg_drawn_lines;
u8 g_vs_msg_state_after_open;
u8 g_vs_msg_closing;
u8 g_vs_msg_line_index;
u8 g_vs_msg_box_center_y;
u8 g_vs_msg_page_scrolls;
u8 g_vs_msg_state;
u8 g_vs_msg_pen_x_in_tile;
u8 g_vs_msg_choice_index;
u8 g_vs_msg_box_style;
u8 g_vs_msg_char_count;
u8 g_vs_msg_bg2_next_tile;
u8 g_vs_msg_box_top;
u8 g_vs_msg_box_center_x;
s16 g_vs_current_msg_id;
s16 g_vs_msg_choice_touch_anchor_y;
s16 g_vs_msg_choice_touch_drag_y;
u8 g_vs_msg_choice_positions[4];
int* g_vs_message_info_section;
int g_vs_message_data_section;
int g_vs_current_msg_entry;
int g_vs_message_bank_header;
int g_vs_message_entries;
u8* g_vs_msg_text_cursor;
void* g_vs_msg_font_work_buffer;
int g_vs_message_bank_base;
int g_vs_msg_text_code_index;
int g_vs_msg_glyph_count;
u8 g_vs_msg_char_widths[0x3c];
u32 g_vs_msg_glyph_buffer[0x3c0];
extern u8 s_small_font_glyph_widths[];
extern u8 s_large_font_glyph_widths[];
extern s32 g_frame_step;
extern u32 g_next_actor_update_mask;
extern u8 g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern u16 g_pad_data_pressed[];
extern s32 g_global_timer;
extern struct OamEntry g_message_wait_marker_tinted;
extern struct OamEntry g_message_wait_marker;
extern struct OamEntry g_message_choice_cursor;
extern struct OamEntry g_message_choice_cursor_blink;
extern int s_vs_messages_french[296];
extern int s_vs_messages_english[328];
extern int s_vs_messages_italian[344];
extern int s_vs_messages_spanish[368];
extern int s_vs_messages_german[376];
extern const u16 s_japanese_glyph_to_unicode[256] = {
    0xff10, 0xff11, 0xff12, 0xff13, 0xff14, 0xff15, 0xff16, 0xff17, 0xff18, 0xff19, 0xff21, 0xff22, 0xff23,
    0xff24, 0xff25, 0xff26, 0xff27, 0xff28, 0xff29, 0xff2a, 0xff2b, 0xff2c, 0xff2d, 0xff2e, 0xff2f, 0xff30,
    0xff31, 0xff32, 0xff33, 0xff34, 0xff35, 0xff36, 0xff37, 0xff38, 0xff39, 0xff3a, 0x300c, 0x300d, 0xff1f,
    0xff01, 0x301c, 0xff0c, 0x0000, 0x0000, 0x0000, 0xff41, 0xff42, 0xff43, 0xff44, 0xff45, 0xff46, 0xff47,
    0xff48, 0xff49, 0xff4a, 0xff4b, 0xff4c, 0xff4d, 0xff4e, 0xff4f, 0xff50, 0xff51, 0xff52, 0xff53, 0xff54,
    0xff55, 0xff56, 0xff57, 0xff58, 0xff59, 0xff5a, 0x2212, 0xff0e, 0x0060, 0xff1a, 0xff1b, 0xff06, 0x3000,
    0xff0f, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
extern const u16 s_latin_glyph_to_unicode[256] = {
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x0041, 0x0042, 0x0043,
    0x0044, 0x0045, 0x0046, 0x0047, 0x0048, 0x0049, 0x004a, 0x004b, 0x004c, 0x004d, 0x004e, 0x004f, 0x0050,
    0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057, 0x0058, 0x0059, 0x005a, 0,      0,      0x003f,
    0x0021, 0xff5e, 0x002c, 0x201c, 0x201d, 0x2022, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067,
    0x0068, 0x0069, 0x006a, 0x006b, 0x006c, 0x006d, 0x006e, 0x006f, 0x0070, 0x0071, 0x0072, 0x0073, 0x0074,
    0x0075, 0x0076, 0x0077, 0x0078, 0x0079, 0x007a, 0x002d, 0x002e, 0x0027, 0x003a, 0x003b, 0x0026, 0x0020,
    0x002f, 0x00a0, 0x20ac, 0x00a0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x005e, 0x2030, 0x0160,
    0x003c, 0x0152, 0x00a0, 0x017d, 0x00a0, 0x00a0, 0x2018, 0x2019, 0x00a0, 0x00a0, 0x2022, 0x2013, 0x2014,
    0x007e, 0x2122, 0x0161, 0x003e, 0x0153, 0x00a0, 0x017e, 0x0178, 0x00a0, 0x00a1, 0x00a2, 0x00a3, 0x00a4,
    0x00a5, 0x00a6, 0x00a7, 0x00a8, 0x00a9, 0x00aa, 0x00ab, 0x00ac, 0x00ad, 0x00ae, 0x00af, 0x00b0, 0x00b1,
    0x00b2, 0x00b3, 0x00b4, 0x00b5, 0x00b6, 0x00b7, 0x00b8, 0x00b9, 0x00ba, 0x00bb, 0x00bc, 0x00bd, 0x00be,
    0x00bf, 0x00c0, 0x00c1, 0x00c2, 0x00c3, 0x00c4, 0x00c5, 0x00c6, 0x00c7, 0x00c8, 0x00c9, 0x00ca, 0x00cb,
    0x00cc, 0x00cd, 0x00ce, 0x00cf, 0x00d0, 0x00d1, 0x00d2, 0x00d3, 0x00d4, 0x00d5, 0x00d6, 0x00d7, 0x00d8,
    0x00d9, 0x00da, 0x00db, 0x00dc, 0x00dd, 0x00de, 0x00df, 0x00e0, 0x00e1, 0x00e2, 0x00e3, 0x00e4, 0x00e5,
    0x00e6, 0x00e7, 0x00e8, 0x00e9, 0x00ea, 0x00eb, 0x00ec, 0x00ed, 0x00ee, 0x00ef, 0x00f0, 0x00f1, 0x00f2,
    0x00f3, 0x00f4, 0x00f5, 0x00f6, 0x00f7, 0x00f8, 0x00f9, 0x00fa, 0x00fb, 0x00fc, 0x00fd, 0x00fe, 0x00ff,
    0x0028, 0x0029, 0x002a, 0x005b, 0x005d, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
};
u8 s_vs_star_glyph_pairs[8] __attribute__((aligned(2))) = { 242, 244, 246, 248, 250, 252, 254, 0 };
u16 s_vs_decimal_place_values[4] = { 100, 10, 1, 0 };
u8 g_vs_player_name_glyphs[12] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0,
};
u8 s_vs_digit_glyphs[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0 };
void (*g_msg_gen_text_funcs_vs[3])(void) = {
    (void (*)(void))&DialogMessage::add_number_vs,
    (void (*)(void))&DialogMessage::add_choice_vs,
    (void (*)(void))&DialogMessage::add_char_pair_vs,
};
u32 s_vs_glyph_row_low_masks[8] = {
    0x00000000, 0x0000000f, 0x000000ff, 0x00000fff, 0x0000ffff, 0x000fffff, 0x00ffffff, 0x0fffffff,
};
int s_vs_text_color_masks[8] = {
    0xffffffff, 0xdddddddd, 0xbbbbbbbb, 0x99999999, 0x77777777, 0x55555555, 0x33333333, 0x11111111,
};
u32 s_vs_glyph_row_high_masks[8] = {
    0xffffffff, 0xfffffff0, 0xffffff00, 0xfffff000, 0xffff0000, 0xfff00000, 0xff000000, 0xf0000000,
};

extern MBUserInfo* link_get_player_profile(int index);
extern void decompress_lz16(void* src, void* dst);
extern void* load_file(int handle);
#include "engine/render/sprite_oam.h"
#include "nitro/mi/mi_memory_ops.h"

extern PadInputState g_controller_inputs[];
}
extern u8 count_stars(void);
extern int num_rabbits_caught(void);
void message_draw_line_bg2_vs(void);

struct MsgTextChar {
    u8 escape;
    u8 length;
    u8 command;
    u8 index_hi;
    u8 index_lo;
    u8 mode;
    u8 base;
};

inline bool char_differs(u16 a, u16 b)
{
    return a != b;
}

s32 get_language_index_vs(void)
{
    s32 lang = get_owner_language();
    switch (lang) {
        case OWNER_LANGUAGE_FRENCH:
            return VS_LANGUAGE_FRENCH;
        case OWNER_LANGUAGE_GERMAN:
            return VS_LANGUAGE_GERMAN;
        case OWNER_LANGUAGE_ITALIAN:
            return VS_LANGUAGE_ITALIAN;
        case OWNER_LANGUAGE_SPANISH:
            return VS_LANGUAGE_SPANISH;
        default:
            return VS_LANGUAGE_ENGLISH;
    }
}

void DialogMessage::load_player_name_vs(int arg)
{
    MBUserInfo* cursor;
    int i;
    int j;
    u8* out;
    int num_items;
    u16 val;
    cursor = link_get_player_profile(g_vs_name_player_slot);
    i = 0;
    g_vs_player_name_length = cursor->nameLength;
    num_items = g_vs_player_name_length;
    if (num_items <= 0) {
        return;
    }
    out = g_vs_player_name_glyphs;
    do {
        val = cursor->name[i];
        j = 0;
        while (char_differs(s_japanese_glyph_to_unicode[j], val)
               && char_differs(s_latin_glyph_to_unicode[j], val) && j < MSG_NUM_GLYPH_CODES) {
            j++;
        }

        if (j == MSG_NUM_GLYPH_CODES) {
            *out = MSG_CHAR_UNKNOWN;
        } else {
            *out = j;
        }
        if (arg >= 0) {
            if (arg == 0) {
                g_vs_msg_line_width += s_small_font_glyph_widths[*out];
            } else {
                g_vs_msg_line_width += s_large_font_glyph_widths[*out];
            }
            g_vs_msg_char_count += 1;
        }
        i++;
        out++;
    } while (i < num_items);
}

void DialogMessage::add_choice_vs()
{
    struct TextCommand {
        u8 bytes[8];
    };
    struct TextCommand* cursor = (struct TextCommand*)g_vs_msg_text_cursor;
    u16 v = cursor->bytes[4] | (cursor->bytes[3] << 8);
    u8 index;
    switch (v) {
        case 0:
            g_vs_msg_choice_line = g_vs_msg_line_index;
            break;
        case 1:
            index = g_vs_msg_choice_index;
            g_vs_msg_choice_index = index + 1;
            g_vs_msg_choice_positions[index] = g_vs_msg_char_count;
            add_char_vs(MSG_CHAR_SPACER);
            g_vs_msg_choice_mode = MSG_CHOICE_MODE_ROW;
            break;
        case MSG_CHOICE_MODE_TOUCH_DRAG:
            index = g_vs_msg_choice_index;
            g_vs_msg_choice_index = index + 1;
            g_vs_msg_choice_positions[index] = g_vs_msg_line_index;
            add_char_vs(MSG_CHAR_SPACER);
            g_vs_msg_choice_mode = MSG_CHOICE_MODE_TOUCH_DRAG;
            break;
        case MSG_CHOICE_MODE_COLUMN:
            index = g_vs_msg_choice_index;
            g_vs_msg_choice_index = index + 1;
            g_vs_msg_choice_positions[index] = g_vs_msg_line_index;
            add_char_vs(MSG_CHAR_SPACER);
            g_vs_msg_choice_mode = MSG_CHOICE_MODE_COLUMN;
            break;
    }
}

void DialogMessage::add_number_vs(void)
{
    u8* g;
    int mode;
    int sub;
    int number;
    int seen;
    int i;
    int q;
    int cnt;
    int n2;
    g = g_vs_msg_text_cursor;
    mode = (u16)(g[4] | (g[3] << 8));
    switch (mode) {
        case 0:
            sub = g[5];
            number = 0;
            seen = number;
            cnt = g[6];
            switch (sub) {
                case 0:
                    number = (u8)(cnt - count_stars());
                    break;
                case 1:
                    number = (u8)num_rabbits_caught();
                    break;
            }
            for (i = 0; i < MSG_NUMBER_DIGITS; i++) {
                q = number / s_vs_decimal_place_values[i];
                if (q != 0 || seen != 0 || i == MSG_NUMBER_DIGITS - 1) {
                    DialogMessage::add_char_vs(s_vs_digit_glyphs[q]);
                    seen = 1;
                }
                number = (u8)(number % s_vs_decimal_place_values[i]);
            }
            break;
        case 1:
            load_player_name_vs(-1);
            n2 = 0;
            if ((int)g_vs_player_name_length > 0) {
                u8* pp = g_vs_player_name_glyphs;
                do {
                    DialogMessage::add_char_vs(*pp);
                    n2++;
                    pp++;
                } while (n2 < g_vs_player_name_length);
            }
            break;
    }
}

void DialogMessage::add_char_pair_vs()
{
    struct MsgTextChar* state = (struct MsgTextChar*)g_vs_msg_text_cursor;
    u16 index = state->index_lo | (state->index_hi << 8);
    add_char_vs(s_vs_star_glyph_pairs[index]);
    add_char_vs((u8)(s_vs_star_glyph_pairs[index] + 1));
}

void DialogMessage::scroll_text_vs(void)
{
    int cnt;
    int i;
    int j;
    u32* base;

    base = (u32*)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);

    for (i = 0; i < (cnt = ((TextEntry*)g_vs_current_msg_entry)->line_count * 2); i++) {
        for (j = 0; j < g_vs_msg_line_tiles; j++) {
            MI_CpuCopy32(base + MSG_SCROLL_ROWS, base, MSG_SCROLL_ROWS * sizeof(u32));
            if (i == ((TextEntry*)g_vs_current_msg_entry)->line_count * 2 - 1) {
                base[MSG_SCROLL_ROWS + 0] = 0;
                base[MSG_SCROLL_ROWS + 1] = 0;
                base[MSG_SCROLL_ROWS + 2] = 0;
                base[MSG_SCROLL_ROWS + 3] = 0;
            } else {
                MI_CpuCopy32(
                        base + g_vs_msg_line_tiles * MSG_TILE_WORDS,
                        base + MSG_SCROLL_ROWS,
                        MSG_SCROLL_ROWS * sizeof(u32)
                );
            }
            base += MSG_TILE_WORDS;
        }
    }

    {
        u32 col;
        int row_idx;
        u8 rem;
        int count;
        int j;
        int blk;
        int word_idx;
        u8* inc;
        u32* dst;
        int i2;
        int i3;

        dst = (u32*)((int)G2_GetBG3CharPtr() + ((g_vs_msg_line_tiles * (cnt - 1) + MSG_GLYPH_FIRST_TILE) << 5)
                     + MSG_SCROLL_ROWS * sizeof(u32));
        col = g_vs_msg_line_indent;
        count = g_vs_msg_char_count;

        j = 0;
        if (count > 0) {
            row_idx = g_vs_msg_scroll_step;
            inc = g_vs_msg_char_widths;
            do {
                u32* q;
                rem = col & MSG_TILE_PX_MASK;
                blk = col >> 3;
                word_idx = blk << 3;
                q = &dst[word_idx];
                q[0] |= s_vs_glyph_row_high_masks[rem] & g_vs_msg_glyph_buffer[row_idx + 0];
                q[1] |= s_vs_glyph_row_high_masks[rem] & g_vs_msg_glyph_buffer[row_idx + 1];
                i2 = row_idx + 2;
                q[2] |= s_vs_glyph_row_high_masks[rem] & g_vs_msg_glyph_buffer[i2];
                i3 = row_idx + 3;
                q[3] |= s_vs_glyph_row_high_masks[rem] & g_vs_msg_glyph_buffer[i3];
                if (rem != 0) {
                    q[MSG_TILE_WORDS + 0]
                            = s_vs_glyph_row_low_masks[rem] & g_vs_msg_glyph_buffer[row_idx + 0];
                    q[MSG_TILE_WORDS + 1]
                            = s_vs_glyph_row_low_masks[rem] & g_vs_msg_glyph_buffer[row_idx + 1];
                    q[MSG_TILE_WORDS + 2] = s_vs_glyph_row_low_masks[rem] & g_vs_msg_glyph_buffer[i2];
                    q[MSG_TILE_WORDS + 3] = s_vs_glyph_row_low_masks[rem] & g_vs_msg_glyph_buffer[i3];
                }
                col = (u8)(col + *inc);
                row_idx += MSG_GLYPH_HEIGHT;
                inc++;
                j++;
            } while (j < count);
        }
    }

    g_vs_msg_scroll_step += MSG_SCROLL_ROWS - 1;
}

void DialogMessage::blit_glyph_vs(int screen, int c, u32 x, void* buf)
{
    u32* chr;
    int pitch;
    if (screen == 1)
        chr = (u32*)((char*)G2_GetBG2CharPtr()
                     + ((g_vs_msg_bg2_next_tile + MSG_GLYPH_SECOND_BLOCK_TILE + (x >> 3)) << 5));
    else if (screen == 0)
        chr = (u32*)((char*)G2S_GetBG0CharPtr()
                     + ((g_vs_msg_line_tiles + MSG_GLYPH_FIRST_TILE + (x >> 3)) << 5));
    else
        chr = (u32*)((char*)G2_GetBG3CharPtr()
                     + ((g_vs_msg_line_tiles + MSG_GLYPH_FIRST_TILE + (x >> 3)) << 5));

    if ((x & MSG_LARGE_FONT_COL_MASK) == 0) {
        MI_CpuCopy32(
                (char*)buf
                        + ((((c & MSG_LARGE_FONT_COL_MASK) << 1) + ((c & MSG_LARGE_FONT_ROW_MASK) << 2))
                           << 5),
                chr,
                MSG_TILE_PAIR_BYTES
        );
        pitch = MSG_PX_TO_TILES(g_vs_msg_line_width);
        MI_CpuCopy32(
                (char*)buf
                        + (((c & MSG_LARGE_FONT_COL_MASK)
                            + (((c & MSG_LARGE_FONT_ROW_MASK) << 1) + MSG_FONT_SHEET_COLUMNS / 2))
                           << 6),
                (chr + pitch * MSG_TILE_WORDS),
                MSG_TILE_PAIR_BYTES
        );
    } else {
        int lo;
        int hi;
        u32* src;
        int m;
        u32* src2;
        int index;
        int i;
        short rem;
        short num_items;
        int stride;
        int k;
        int sh;
        int rsh;
        lo = c & MSG_LARGE_FONT_COL_MASK;
        hi = c & MSG_LARGE_FONT_ROW_MASK;
        src = (u32*)((char*)buf + (((lo << 1) + (hi << 2)) << 5));
        src2 = src + MSG_TILE_WORDS;
        num_items = (int)s_large_font_glyph_widths[c];
        i = 0;
        stride = (MSG_PX_TO_TILES(g_vs_msg_line_width)) << 3;
        m = x & MSG_TILE_PX_MASK;
        sh = m << 2;
        k = MSG_TILE_PX - m;
        rsh = k << 2;
        for (; i < MSG_GLYPH_HEIGHT; i++) {
            index = (i >> 3) * stride + (i & MSG_TILE_PX_MASK);
            chr[index] |= *src << sh;
            rem = num_items;
            rem -= k;
            if (rem > 0) {
                (chr + index)[MSG_TILE_WORDS] = (*src >> rsh) | (*src2 << sh);
                rem = rem - MSG_TILE_PX;
            }
            if (rem > 0)
                *(u32*)((char*)chr + (index << 2) + MSG_TILE_PAIR_BYTES) = *src2 >> rsh;
            src += 1;
            src2 += 1;
            if (i == MSG_TILE_PX_MASK) {
                src += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
                src2 += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
            }
        }
    }
}

void DialogMessage::draw_glyph_run_vs(int sl)
{
    int base;
    int acc;
    int m;
    int z;
    int i;
    u8* cmd;
    u8 op;

    acc = g_vs_msg_line_indent;
    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    m = -1;
    z = 0;

    for (;;) {
        cmd = g_vs_msg_text_cursor;
        op = cmd[0];
        switch (op) {
            case MSG_CODE_LINE_END:
                return;
            case MSG_CODE_ESCAPE: {
                int param = cmd[2];
                int val;
                g_vs_msg_text_code_index = param;
                val = (u16)(cmd[4] | (cmd[3] << 8));
                if (param == 1 && val == 1) {
                    load_player_name_vs(m);
                    i = z;
                    if (i < g_vs_player_name_length) {
                        u8* cursor = g_vs_player_name_glyphs;
                        do {
                            blit_glyph_vs(sl, *cursor, acc, (void*)base);
                            acc = (u8)(acc + s_large_font_glyph_widths[*cursor]);
                            cursor++;
                            i++;
                        } while (i < g_vs_player_name_length);
                    }
                }
                g_vs_msg_text_cursor = g_vs_msg_text_cursor + g_vs_msg_text_cursor[1];
                break;
            }
            case MSG_CODE_END:
                return;
            default:
                blit_glyph_vs(sl, op, acc, (void*)base);
                acc = (u8)(acc + s_large_font_glyph_widths[op]);
                g_vs_msg_text_cursor = g_vs_msg_text_cursor + 1;
                break;
        }
    }
}

void DialogMessage::draw_line_vs(int num_items)
{
    u32* dst;
    int i;
    u32 col;
    int j;
    int col0;
    int skip;
    int count;
    int blk;
    int word_idx;
    u8 rem;

    if (g_vs_msg_draw_on_sub_bg0 != 0)
        dst = (u32*)((char*)G2S_GetBG0CharPtr()
                     + (((g_vs_msg_drawn_lines * g_vs_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE) << 5));
    else
        dst = (u32*)((char*)G2_GetBG3CharPtr()
                     + (((g_vs_msg_drawn_lines * g_vs_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE) << 5));

    skip = (num_items - 1) << 5;
    col0 = g_vs_msg_line_indent;
    count = g_vs_msg_char_count;
    col = col0;

    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        for (j = 0; j < count; j++) {
            blk = col >> 3;
            word_idx = blk << 3;
            rem = col & MSG_TILE_PX_MASK;
            dst[word_idx] = (s_vs_glyph_row_high_masks[rem] & g_vs_msg_glyph_buffer[i + j * MSG_GLYPH_HEIGHT])
                    | dst[word_idx];
            if (rem != 0)
                (&dst[word_idx])[MSG_TILE_WORDS] = s_vs_glyph_row_low_masks[rem]
                        & *(u32*)((char*)g_vs_msg_glyph_buffer + ((i + j * MSG_GLYPH_HEIGHT) << 2));
            col = (u8)(col + g_vs_msg_char_widths[j]);
        }
        dst++;
        if (i == MSG_TILE_PX_MASK)
            dst = (u32*)((char*)dst + skip);
        col = col0;
    }
    g_vs_msg_drawn_lines++;
}

void DialogMessage::add_char_vs(u8 c)
{
    int i;
    int* ip;
    unsigned int word;
    unsigned int masked;
    int mask;
    int sh;
    sh = g_vs_loaded_font_kind;
    if (sh == MSG_FONT_KIND_MAIN_BG1) {
        ip = (int*)(((char*)g_vs_msg_font_work_buffer)
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    } else if (sh == MSG_FONT_KIND_SUB_BG1) {
        ip = (int*)(((char*)G2S_GetBG1CharPtr())
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    } else {
        ip = (int*)(((char*)G2_GetBG3CharPtr())
                    + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    }
    mask = s_vs_text_color_masks[g_vs_msg_box_style];
    sh = g_vs_msg_pen_x_in_tile;
    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        word = *(ip++);
        masked = word;
        masked = masked & mask;
        if (sh != 0) {
            masked = (masked >> ((MSG_TILE_PX - sh) << 2)) | (masked << (sh << 2));
            g_vs_msg_glyph_buffer[g_vs_msg_glyph_count] = masked;
        } else {
            g_vs_msg_glyph_buffer[g_vs_msg_glyph_count] = masked;
        }
        if (i == MSG_TILE_PX_MASK) {
            ip += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
        }
        g_vs_msg_glyph_count = g_vs_msg_glyph_count + 1;
    }

    {
        unsigned char width = s_small_font_glyph_widths[c];
        g_vs_msg_pen_x_in_tile = (sh + width) & MSG_TILE_PX_MASK;
        g_vs_msg_char_widths[g_vs_msg_char_count] = width;
        g_vs_msg_line_width = g_vs_msg_line_width + width;
        g_vs_msg_char_count = g_vs_msg_char_count + 1;
    }
}

void DialogMessage::measure_line_vs(void* arg)
{
    int i;
    u8* base;
    u8 cmd;
    u8* entry;
    u32 type;
    u16 v;

    g_vs_msg_char_count = 0;
    g_vs_msg_line_width = 0;
    i = 0;

    for (;;) {
        base = g_vs_msg_text_cursor;
        cmd = base[i];
        switch (cmd) {
            case MSG_CODE_END:
                g_vs_msg_state = MSG_STATE_WAIT_CLOSE;
                return;
            case MSG_CODE_ESCAPE:
                entry = base + i;
                type = entry[2];
                g_vs_msg_text_code_index = type;
                v = entry[4] | (entry[3] << 8);
                if (type == 1 && v == 1)
                    load_player_name_vs((int)arg);
                entry = g_vs_msg_text_cursor + i;
                i += entry[1];
                break;
            case MSG_CODE_LINE_END:
                g_vs_msg_state = MSG_STATE_DRAW_LINE;
                return;
            default:
                if (arg == 0)
                    g_vs_msg_line_width += s_small_font_glyph_widths[cmd];
                else
                    g_vs_msg_line_width += s_large_font_glyph_widths[cmd];
                i += 1;
                g_vs_msg_char_count += 1;
                break;
        }
    }
}

void DialogMessage::layout_line_vs()
{
    int flag;
    u8* cursor;
    u8 op;
    u8 m;

    g_vs_msg_pen_x_in_tile = g_vs_msg_line_indent & MSG_TILE_PX_MASK;
    flag = 0;
    if (g_vs_msg_append_to_line == 0) {
        volatile int zero = 0;
        g_vs_msg_glyph_count = 0;
        g_vs_msg_char_count = 0;
        g_vs_msg_line_width = 0;
        MI_CpuFill32(g_vs_msg_glyph_buffer, zero, sizeof(g_vs_msg_glyph_buffer));
    }

    for (;;) {
        cursor = g_vs_msg_text_cursor;
        op = *cursor;
        switch (op) {
            case MSG_CODE_END:
                if (flag != 0) {
                    if (g_vs_msg_page_scrolls == 0) {
                        g_vs_msg_state = MSG_STATE_DRAW_LINE;
                    } else {
                        g_vs_msg_state = MSG_STATE_SCROLL;
                        g_vs_msg_scroll_step = 0;
                    }
                    g_vs_msg_line_index++;
                    return;
                } else {
                    if (g_vs_msg_page_scrolls != 0) {
                        u8* s = (u8*)g_vs_current_msg_entry;
                        u8 cc = g_vs_msg_line_index;
                        if (cc < ((TextEntry*)s)->line_count) {
                            g_vs_msg_line_index = cc + 1;
                            g_vs_msg_scroll_step = 0;
                            g_vs_msg_state = MSG_STATE_SCROLL;
                            flag = 0;
                            return;
                        }
                        m = g_vs_msg_choice_mode;
                        if (m == MSG_CHOICE_MODE_ROW) {
                            g_vs_msg_state = MSG_STATE_CHOICE_ROW;
                            g_vs_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_TOUCH_DRAG) {
                            g_vs_msg_state = MSG_STATE_CHOICE_TOUCH_DRAG;
                            g_vs_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_COLUMN) {
                            g_vs_msg_state = MSG_STATE_CHOICE_COLUMN;
                            g_vs_msg_choice_index = 0;
                        } else {
                            g_vs_msg_state = MSG_STATE_WAIT_CLOSE;
                        }
                        return;
                    } else {
                        m = g_vs_msg_choice_mode;
                        if (m == MSG_CHOICE_MODE_ROW) {
                            g_vs_msg_state = MSG_STATE_CHOICE_ROW;
                            g_vs_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_TOUCH_DRAG) {
                            g_vs_msg_state = MSG_STATE_CHOICE_TOUCH_DRAG;
                            g_vs_msg_choice_index = 0;
                        } else if (m == MSG_CHOICE_MODE_COLUMN) {
                            g_vs_msg_state = MSG_STATE_CHOICE_COLUMN;
                            g_vs_msg_choice_index = 0;
                        } else {
                            g_vs_msg_state = MSG_STATE_WAIT_CLOSE;
                        }
                        return;
                    }
                }
            case MSG_CODE_ESCAPE: {
                u8 index = cursor[2];
                g_vs_msg_text_code_index = index;
                (g_msg_gen_text_funcs_vs + index)[-1]();
                cursor = g_vs_msg_text_cursor;
                g_vs_msg_text_cursor = cursor + cursor[1];
                break;
            }
            case MSG_CODE_LINE_END:
                if (g_vs_msg_page_scrolls != 0) {
                    u8* s = (u8*)g_vs_current_msg_entry;
                    u8 cc = g_vs_msg_line_index;
                    if (cc != ((TextEntry*)s)->line_count) {
                        g_vs_msg_line_index = cc + 1;
                        g_vs_msg_state = MSG_STATE_SCROLL;
                        g_vs_msg_scroll_step = 0;
                        if (g_vs_msg_line_index != ((TextEntry*)s)->line_count)
                            g_vs_msg_text_cursor = cursor + 1;
                    } else {
                        g_vs_msg_state = MSG_STATE_WAIT_PAGE;
                    }
                    return;
                } else {
                    u8* s = (u8*)g_vs_current_msg_entry;
                    u8 cc = g_vs_msg_line_index;
                    if (cc != ((TextEntry*)s)->line_count) {
                        g_vs_msg_line_index = cc + 1;
                        if (g_vs_msg_line_index != ((TextEntry*)s)->line_count)
                            g_vs_msg_text_cursor = cursor + 1;
                        g_vs_msg_state = MSG_STATE_DRAW_LINE;
                    } else {
                        g_vs_msg_state = MSG_STATE_WAIT_PAGE;
                    }
                    return;
                }
            default:
                add_char_vs(op);
                g_vs_msg_text_cursor++;
                flag = 1;
                break;
        }
    }
}

int DialogMessage::update_window_vs(void)
{
    if (g_vs_msg_closing == 0) {
        if (g_vs_msg_box_win_left > g_vs_msg_box_left && g_vs_msg_box_win_top > g_vs_msg_box_top) {
            int t;
            s16 v;
            int mask;

            g_vs_msg_open_anim_step++;
            t = g_vs_msg_open_anim_step * (g_vs_msg_box_center_x - g_vs_msg_box_left + 1);
            t = g_vs_msg_box_center_x - t / 8;
            v = t;
            if (v < 0)
                g_vs_msg_box_win_left = 0;
            else
                g_vs_msg_box_win_left = t;
            t = g_vs_msg_open_anim_step * (g_vs_msg_box_center_y - g_vs_msg_box_top + 1);
            g_vs_msg_box_win_top = g_vs_msg_box_center_y - t / 8;
            mask = 0;
            if (g_vs_msg_box_win_left <= g_vs_msg_box_left) {
                g_vs_msg_box_win_left = g_vs_msg_box_left;
                mask = MSG_OPEN_LEFT_ARRIVED;
            }
            if (g_vs_msg_box_win_top <= g_vs_msg_box_top) {
                mask |= MSG_OPEN_TOP_ARRIVED;
                g_vs_msg_box_win_top = g_vs_msg_box_top;
            }
            if (mask == (MSG_OPEN_LEFT_ARRIVED | MSG_OPEN_TOP_ARRIVED))
                g_vs_msg_state = g_vs_msg_state_after_open;

            if (g_vs_loaded_font_kind != 0) {
                G2S_SetWnd0Position(
                        g_vs_msg_box_win_left,
                        g_vs_msg_box_win_top,
                        g_vs_msg_box_center_x * 2 - g_vs_msg_box_win_left + 1,
                        g_vs_msg_box_center_y * 2 - g_vs_msg_box_win_top + 1
                );
            } else {
                G2_SetWnd0Position(
                        g_vs_msg_box_win_left,
                        g_vs_msg_box_win_top,
                        g_vs_msg_box_center_x * 2 - g_vs_msg_box_win_left + 1,
                        g_vs_msg_box_center_y * 2 - g_vs_msg_box_win_top + 1
                );
            }
            return 0;
        }
        return 1;
    }

    if (g_vs_msg_box_win_left < g_vs_msg_box_center_x && g_vs_msg_box_win_top < g_vs_msg_box_center_y) {
        int t;
        int t2;

        g_vs_msg_open_anim_step--;
        t = g_vs_msg_open_anim_step * (g_vs_msg_box_center_x - g_vs_msg_box_left + 1);
        t2 = g_vs_msg_open_anim_step * (g_vs_msg_box_center_y - g_vs_msg_box_top + 1);
        g_vs_msg_box_win_left = g_vs_msg_box_center_x - t / 8;
        g_vs_msg_box_win_top = g_vs_msg_box_center_y - t2 / 8;
        g_vs_msg_box_win_left += MSG_BOX_CLOSE_STEP_X;
        g_vs_msg_box_win_top += MSG_BOX_CLOSE_STEP_Y;
        if (g_vs_msg_box_win_left >= g_vs_msg_box_center_x)
            g_vs_msg_box_win_left = g_vs_msg_box_center_x;
        if (g_vs_msg_box_win_top >= g_vs_msg_box_center_y)
            g_vs_msg_box_win_top = g_vs_msg_box_center_y;

        if (g_vs_loaded_font_kind != 0) {
            G2S_SetWnd0Position(
                    g_vs_msg_box_win_left,
                    g_vs_msg_box_win_top,
                    g_vs_msg_box_center_x * 2 - g_vs_msg_box_win_left + 1,
                    g_vs_msg_box_center_y * 2 - g_vs_msg_box_win_top + 1
            );
        } else {
            G2_SetWnd0Position(
                    g_vs_msg_box_win_left,
                    g_vs_msg_box_win_top,
                    g_vs_msg_box_center_x * 2 - g_vs_msg_box_win_left + 1,
                    g_vs_msg_box_center_y * 2 - g_vs_msg_box_win_top + 1
            );
        }
        return 0;
    }

    g_vs_msg_box_open = 0;
    g_vs_msg_closing = 0;
    if (g_vs_loaded_font_kind != 0) {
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

void DialogMessage::update_vs(void)
{
    switch (g_vs_msg_state) {
        case MSG_STATE_IDLE:
        case MSG_STATE_WAIT_CLOSE:
            break;
        case MSG_STATE_LAYOUT: {
            g_vs_msg_line_indent = 0;
            DialogMessage::layout_line_vs();
            return;
        }
        case MSG_STATE_DRAW_LINE: {
            draw_line_vs(g_vs_msg_line_tiles);
            g_vs_msg_state = MSG_STATE_LAYOUT;
            return;
        }
        case MSG_STATE_SCROLL: {
            g_vs_msg_line_indent = 0;
            scroll_text_vs();
            g_vs_msg_scroll_step += 1;
            if (g_vs_msg_scroll_step != MSG_GLYPH_HEIGHT) {
                return;
            }
            g_vs_msg_state = MSG_STATE_LAYOUT;
            g_vs_msg_line_indent = 0;
            DialogMessage::layout_line_vs();
            return;
        }
        case MSG_STATE_CHOICE_ROW: {
            s16 t;
            if (is_button_input_valid() != 0) {
                g_vs_msg_choice_result = g_vs_msg_choice_index + 1;
                g_vs_msg_closing = 1;
                return;
            }
            t = g_controller_inputs[g_active_player_slot].nx;
            if (t > MSG_STICK_THRESHOLD) {
                g_vs_msg_choice_index = 1;
            } else if (t < -MSG_STICK_THRESHOLD) {
                g_vs_msg_choice_index = 0;
            } else if (g_save_block.file.controller_mode == 0
                       && (g_pad_data_pressed[g_active_player_slot * 2] & (PAD_KEY_RIGHT | PAD_KEY_LEFT))) {
                g_vs_msg_choice_index ^= 1;
            }
            {
                int cursor_x = g_vs_msg_choice_positions[g_vs_msg_choice_index] * MSG_VS_CHOICE_CHAR_PX
                        + g_vs_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_vs_msg_box_top + (g_vs_msg_choice_line * MSG_CHOICE_LINE_PX)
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
        case MSG_STATE_CHOICE_COLUMN: {
            s16 t;
            if (is_button_input_valid() != 0) {
                g_vs_msg_choice_result = g_vs_msg_choice_index + 1;
                g_vs_msg_closing = 1;
                return;
            }
            t = g_controller_inputs[g_active_player_slot].ny;
            if (t > MSG_STICK_THRESHOLD) {
                g_vs_msg_choice_index = 1;
            } else if (t < -MSG_STICK_THRESHOLD) {
                g_vs_msg_choice_index = 0;
            } else if (g_save_block.file.controller_mode == 0
                       && (g_pad_data_pressed[g_active_player_slot * 2] & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                g_vs_msg_choice_index ^= 1;
            }
            {
                int cursor_x = g_vs_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_vs_msg_box_top
                        + (g_vs_msg_choice_positions[g_vs_msg_choice_index] * MSG_CHOICE_LINE_PX)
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
            int touch_started;
            int index;
            u8 touch_held;
            if (is_button_input_valid() != 0) {
                g_vs_msg_choice_result = g_vs_msg_choice_index + 1;
                g_vs_msg_closing = 1;
                return;
            }
            index = g_active_player_slot;
            touch_started = 0;
            touch_held = g_touch_info[index].held;
            if (touch_held != 0) {
                if (g_touch_info[index].edge != 0) {
                    touch_started = 1;
                }
            }
            if (touch_started != 0) {
                g_vs_msg_choice_touch_anchor_y = g_touch_info[index].y;
                g_vs_msg_choice_touch_anchor_y -= (s16)(g_vs_msg_choice_index * 8);
            } else if (touch_held != 0) {
                s16 touch_y = g_touch_info[index].y;
                g_vs_msg_choice_touch_drag_y = touch_y - g_vs_msg_choice_touch_anchor_y;
                if (g_vs_msg_choice_touch_drag_y > MSG_TOUCH_DRAG_MAX) {
                    g_vs_msg_choice_touch_drag_y = MSG_TOUCH_DRAG_MAX;
                    g_vs_msg_choice_touch_anchor_y = touch_y - MSG_TOUCH_DRAG_MAX;
                } else if (g_vs_msg_choice_touch_drag_y < 0) {
                    g_vs_msg_choice_touch_drag_y = 0;
                    g_vs_msg_choice_touch_anchor_y = touch_y;
                }
                switch (g_vs_msg_choice_index) {
                    case 0:
                        if (g_vs_msg_choice_touch_drag_y > 0
                            && g_vs_msg_choice_touch_drag_y >= MSG_TOUCH_STEP_PX) {
                            g_vs_msg_choice_index += 1;
                        }
                        break;
                    case 1:
                        if (g_vs_msg_choice_touch_drag_y > 0) {
                            if (g_vs_msg_choice_touch_drag_y >= MSG_TOUCH_DRAG_MAX) {
                                g_vs_msg_choice_index += 1;
                            } else if (g_vs_msg_choice_touch_drag_y <= 6) {
                                g_vs_msg_choice_index -= 1;
                            }
                        }
                        break;
                    case 2:
                        if (g_vs_msg_choice_touch_drag_y > 0 && g_vs_msg_choice_touch_drag_y <= 14) {
                            g_vs_msg_choice_index -= 1;
                        }
                        break;
                }
            } else if (g_save_block.file.controller_mode == 0) {
                u16 mask = g_pad_data_pressed[index * 2];
                if (mask & (PAD_KEY_UP | PAD_KEY_DOWN)) {
                    u8 target = (mask & PAD_KEY_UP) ? 0 : 2;
                    if (g_vs_msg_choice_index != target) {
                        if (target != 0) {
                            g_vs_msg_choice_index += 1;
                        } else {
                            g_vs_msg_choice_index -= 1;
                        }
                    }
                }
            }
            {
                int cursor_x = g_vs_msg_box_left + MSG_CURSOR_OFFSET_X;
                int cursor_y = g_vs_msg_box_top
                        + (g_vs_msg_choice_positions[g_vs_msg_choice_index] * MSG_CHOICE_LINE_PX)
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
            if ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) && is_button_input_valid() != 0) {
                g_vs_msg_text_cursor += 1;
                g_vs_msg_page_scrolls = 1;
                g_vs_msg_line_index = 0;
                g_vs_msg_state = MSG_STATE_LAYOUT;
            }
            if (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)) {
                return;
            }
            {
                int marker_x = ((g_vs_msg_box_center_x * 2) - MSG_WAIT_MARKER_INSET_X) - g_vs_msg_box_left;
                int marker_y = ((g_vs_msg_box_center_y * 2) + MSG_WAIT_MARKER_OFFSET_Y) - g_vs_msg_box_top;
                if (!(g_global_timer & (MSG_CURSOR_BLINK_FRAMES / g_frame_step))) {
                    return;
                }
                if (g_vs_msg_box_style != 0) {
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
    }
}

void DialogMessage::set_text_globals_vs()
{
    int bank_base = g_vs_message_bank_base;
    int info_section = bank_base + MSG_BANK_INFO_OFFSET;
    g_vs_message_bank_header = bank_base;
    g_vs_message_info_section = (int*)info_section;
    int data_section = info_section + ((TextInfoSection*)info_section)->section_size;
    g_vs_message_data_section = data_section;
    g_vs_message_entries = bank_base + MSG_BANK_ENTRIES_OFFSET;
}

void DialogMessage::update_open_message_vs(void)
{
    if (g_vs_msg_box_open == 0)
        return;
    if (update_window_vs() == 0)
        return;
    update_vs();
}

void DialogMessage::display_winner_text_vs(int a)
{
    volatile int li;
    volatile unsigned short ls;
    int index;
    int cursor, s;
    int v;
    int i;
    u16* q;
    int v2;
    int w, num_items;
    u8 c;
    u8 old94;

    g_vs_current_msg_id = VS_MSG_WINNER;
    g_vs_msg_box_open = 0;
    reset_globals_vs();

    index = g_vs_current_msg_id;
    v = g_vs_message_bank_base;
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    g_vs_current_msg_entry = (int)((char*)g_vs_message_entries + index * 8);
    g_vs_msg_text_cursor = (u8*)(v + (sizeof(TextBankHeader) + sizeof(TextDataSection))
                                 + ((TextInfoSection*)g_vs_message_info_section)->section_size
                                 + ((TextEntry*)((char*)g_vs_message_entries + index * 8))->text_offset);

    cursor = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)cursor, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);

    if (a < 0) {
        return;
    }

    g_vs_name_player_slot = a;
    measure_line_vs(0);

    w = MSG_SCREEN_WIDTH - g_vs_msg_line_width;
    g_vs_msg_line_indent = ((w >> 1) & MSG_TILE_PX_MASK);
    q = (u16*)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 0) + (u16)(w / 8 >> 1);
    c = g_vs_msg_line_indent;
    num_items = (g_vs_msg_line_width + c + MSG_TILE_PX_MASK) >> 3;
    i = 0;
    if (num_items > 0) {
        v2 = num_items + MSG_GLYPH_FIRST_TILE;
        do {
            q[i] = (i + MSG_GLYPH_FIRST_TILE);
            (q + i)[MSG_MAP_COLUMNS] = v2;
            v2++;
            i++;
        } while (i < num_items);
    }

    g_vs_msg_append_to_line = 1;
    g_vs_msg_box_style = 4;
    g_vs_msg_pen_x_in_tile = c;
    g_vs_msg_char_count = 0;
    g_vs_msg_line_width = 0;
    old94 = g_vs_msg_draw_on_sub_bg0;
    g_vs_msg_draw_on_sub_bg0 = 0;
    DialogMessage::layout_line_vs();

    g_vs_msg_line_width = g_vs_msg_line_width + g_vs_msg_line_indent;
    draw_line_vs((u8)((g_vs_msg_line_width + MSG_TILE_PX_MASK) >> 3));

    g_vs_msg_draw_on_sub_bg0 = old94;
    g_vs_msg_box_style = 0;
    g_vs_msg_bg2_next_tile = (((g_vs_msg_line_width + MSG_TILE_PX_MASK) >> 3) << 1);
}

void DialogMessage::display_player_name_vs(int screen_tile, int width_tiles, int player_slot)
{
    volatile int li;
    short* scr;
    int base;
    int cnt;
    int acc;
    int i;
    int old;
    unsigned char* cursor;

    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    g_vs_msg_line_tiles = 0;
    g_vs_msg_line_width = 0;
    g_vs_name_player_slot = player_slot;

    {
        int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li = 0;
        MI_CpuFill32((void*)(cp + (g_vs_msg_line_tiles << 5)), li, MSG_MAP_COLUMNS * MSG_TILE_BYTES * 2);
    }
    scr = (short*)((u32)G2S_GetBG0ScrPtr() + screen_tile * 2);
    load_player_name_vs(1);

    old = g_vs_msg_line_width;
    g_vs_msg_line_indent = (((width_tiles << 3) - old) >> 1) & MSG_TILE_PX_MASK;
    acc = g_vs_msg_line_indent;
    cnt = (unsigned char)((width_tiles - MSG_PX_TO_TILES(old)) >> 1);
    g_vs_msg_line_width = old + acc;
    i = 0;
    if (i < g_vs_player_name_length) {
        cursor = g_vs_player_name_glyphs;
        do {
            blit_glyph_vs(0, *cursor, acc, (void*)base);
            acc = (u8)(acc + s_large_font_glyph_widths[*cursor]);
            cursor++;
            i++;
        } while (i < g_vs_player_name_length);
    }

    scr += cnt;
    {
        int j = 0;
        int v2;
        int num_items = MSG_PX_TO_TILES(g_vs_msg_line_width);
        if (num_items > 0) {
            v2 = num_items + MSG_GLYPH_FIRST_TILE;
            do {
                scr[j] = j + MSG_GLYPH_FIRST_TILE;
                (scr + j)[MSG_MAP_COLUMNS] = v2;
                v2++;
                j++;
            } while (j < num_items);
        }
    }
}

void DialogMessage::clear_text_layer_vs(int sub)
{
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;

    if (sub != 0) {
        volatile u16 fill;
        volatile s32 v;
        int* dst = (int*)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        v = 0;
        MI_CpuFill32(dst, v, MSG_GLYPH_CHAR_SIZE);
        MI_CpuFill16(G2_GetBG3ScrPtr(), fill = MSG_BLANK_TILE, MSG_SCREEN_SIZE);
    } else {
        volatile u16 fill;
        volatile s32 v;
        int* dst = (int*)((int)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        v = 0;
        MI_CpuFill32(dst, v, MSG_GLYPH_CHAR_SIZE);
        MI_CpuFill16(G2S_GetBG0ScrPtr(), fill = MSG_BLANK_TILE, MSG_SCREEN_SIZE);
    }
}

#define VS_NAME_STRIP_COLUMNS 12
#define VS_NAME_STRIP_TILES   (VS_NAME_STRIP_COLUMNS * 2)
#define g_vs_msg_line_tiles (*(u8 *)&g_vs_msg_line_tiles)
void DialogMessage::draw_player_name_vs(int tile_pos, int player_slot, int on_main_screen)
{
    volatile unsigned short sv0;
    volatile unsigned short sv2;
    volatile int li4;
    volatile int li8;
    volatile int li_c;
    u32 t;
    char* d;
    u16* base;
    u32 x;
    int i;
    int num_items;
    u8* cursor;
    int v1;

    li4 = 0;
    g_vs_msg_glyph_count = 0;
    g_vs_msg_drawn_lines = 1;
    g_vs_msg_box_open = 0;
    g_vs_msg_line_width = 0;
    g_vs_msg_char_count = 0;
    g_vs_name_player_slot = player_slot;

    MI_CpuFill32(g_vs_msg_glyph_buffer, li4, sizeof(g_vs_msg_glyph_buffer));

    if (on_main_screen == 0) {
        x = (tile_pos * 2 + 8) << 0x15;
        g_vs_msg_draw_on_sub_bg0 = 1;
        t = x >> 16;
        d = (char*)((u32)G2S_GetBG0ScrPtr() + (((x >> 16) & 0xffe0) << 1));
        sv0 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv0, MSG_MAP_COLUMNS * 2 * sizeof(u16));
        if (player_slot < 0)
            return;
        load_player_name_vs(0);
        g_vs_msg_line_indent = ((MSG_SCREEN_WIDTH - g_vs_msg_line_width) >> 1);
        num_items = g_vs_player_name_length;
        g_vs_msg_pen_x_in_tile = g_vs_msg_line_indent & MSG_TILE_PX_MASK;
        g_vs_msg_line_width = 0;
        g_vs_msg_char_count = 0;
        i = 0;
        if (num_items > 0) {
            cursor = g_vs_player_name_glyphs;
            do {
                DialogMessage::add_char_vs(*cursor);
                i++;
                cursor++;
            } while (i < g_vs_player_name_length);
        }
        g_vs_msg_line_tiles = (tile_pos * VS_NAME_STRIP_TILES + g_vs_msg_bg2_next_tile);
        {
            int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            int* dst = (int*)(cp + (g_vs_msg_line_tiles << 5));
            li8 = 0;
            MI_CpuFill32(dst, li8, VS_NAME_STRIP_TILES * MSG_TILE_BYTES);
        }
        base = (u16*)((u32)G2S_GetBG0ScrPtr() + ((t + (g_vs_msg_line_indent >> 3)) << 1));
        {
            u32 ch = g_vs_msg_line_tiles;
            x = ch + MSG_GLYPH_FIRST_TILE;
            v1 = ch + MSG_GLYPH_FIRST_TILE + VS_NAME_STRIP_COLUMNS;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[MSG_MAP_COLUMNS] = v1;
            i++;
            x++;
            v1++;
        } while (i < VS_NAME_STRIP_COLUMNS);
        g_vs_msg_line_indent &= MSG_TILE_PX_MASK;
        g_vs_msg_line_tiles = (g_vs_msg_line_tiles >> 1);
        g_vs_msg_drawn_lines = 1;
        draw_line_vs(VS_NAME_STRIP_COLUMNS);
    } else {
        g_vs_msg_draw_on_sub_bg0 = 0;
        d = (char*)G2_GetBG3ScrPtr() + (tile_pos << 1);
        sv2 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv2, MSG_MAP_COLUMNS * 2 * sizeof(u16));
        load_player_name_vs(0);
        num_items = g_vs_player_name_length;
        g_vs_msg_line_indent = 4;
        g_vs_msg_pen_x_in_tile = 4;
        g_vs_msg_line_width = 0;
        g_vs_msg_char_count = 0;
        i = 0;
        if (num_items > 0) {
            cursor = g_vs_player_name_glyphs;
            do {
                DialogMessage::add_char_vs(*cursor);
                i++;
                cursor++;
            } while (i < g_vs_player_name_length);
        }
        g_vs_msg_line_tiles = (player_slot * VS_NAME_STRIP_TILES + g_vs_msg_bg2_next_tile);
        {
            int cp = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            int* dst = (int*)(cp + (g_vs_msg_line_tiles << 5));
            li_c = 0;
            MI_CpuFill32(dst, li_c, VS_NAME_STRIP_TILES * MSG_TILE_BYTES);
        }
        base = (u16*)((char*)G2_GetBG3ScrPtr() + ((tile_pos + (g_vs_msg_line_indent >> 3)) << 1));
        {
            u32 ch = g_vs_msg_line_tiles;
            x = ch + MSG_GLYPH_FIRST_TILE;
            v1 = ch + MSG_GLYPH_FIRST_TILE + VS_NAME_STRIP_COLUMNS;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[MSG_MAP_COLUMNS] = v1;
            i++;
            x++;
            v1++;
        } while (i < VS_NAME_STRIP_COLUMNS);
        g_vs_msg_line_indent &= MSG_TILE_PX_MASK;
        g_vs_msg_line_tiles = (g_vs_msg_line_tiles >> 1);
        g_vs_msg_drawn_lines = 1;
        draw_line_vs(VS_NAME_STRIP_COLUMNS);
    }
}
#undef g_vs_msg_line_tiles

void DialogMessage::display_recruit_text_vs(void)
{
    volatile unsigned short v;
    volatile int z;
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    {
        int* dst = (int*)((u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        z = 0;
        MI_CpuFill32(dst, z, MSG_GLYPH_CHAR_SIZE);
    }
    {
        char* dst = (char*)G2S_GetBG0ScrPtr();
        v = MSG_BLANK_TILE;
        MI_CpuFill16(dst, v, MSG_SCREEN_SIZE);
    }
    g_vs_current_msg_id = VS_MSG_RECRUIT;
    message_draw_centered_line_vs(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
    g_vs_msg_bg2_next_tile = g_vs_msg_line_tiles;
    draw_player_name_vs(0, 0, 0);
}

void DialogMessage::display_message_vs(int a, int b, short c, int d)
{
    int cursor, s;
    volatile int li0, li1;
    volatile unsigned short ls0, ls1;
    g_vs_current_msg_id = c;
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    if (d >= 0)
        g_vs_name_player_slot = d;
    switch (g_vs_current_msg_id) {
        case VS_MSG_EXTRA_TILES_A:
        case VS_MSG_EXTRA_TILES_B:
            cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            li0 = 0;
            MI_CpuFill32((void*)cursor, li0, MSG_GLYPH_CHAR_SIZE_EXTENDED);
            s = (u32)G2S_GetBG0ScrPtr();
            ls0 = 0x37f;
            MI_CpuFill16((void*)s, ls0, MSG_SCREEN_SIZE);
            break;
        default:
            cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            li1 = 0;
            MI_CpuFill32((void*)cursor, li1, MSG_GLYPH_CHAR_SIZE);
            s = (u32)G2S_GetBG0ScrPtr();
            ls1 = MSG_BLANK_TILE;
            MI_CpuFill16((void*)s, ls1, MSG_SCREEN_SIZE);
            break;
    }
    draw_centered_lines_vs(a, b);
}

void DialogMessage::display_vs_exit_text(unsigned short num_items)
{
    volatile int li;
    volatile unsigned short ls;
    int cursor, s;
    g_vs_current_msg_id = num_items;
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    g_vs_msg_bg2_next_tile = 0;
    cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)cursor, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    message_draw_centered_line_vs(MSG_MAP_POS(8, 0), MSG_MAP_COLUMNS);
    g_vs_current_msg_id = 0x22;
    message_draw_centered_line_vs(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_centered_message_vs(int msgID)
{
    g_vs_current_msg_id = msgID;
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    draw_centered_lines_vs(MSG_MAP_POS(6, 15), 104);
}

void DialogMessage::display_options_menu_text_vs(s16 arg)
{
    volatile int li;
    volatile unsigned short ls;
    int cursor, s;
    cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)cursor, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    display_centered_message_vs(arg);
    g_vs_current_msg_id = VS_MSG_OPTIONS_MENU_LINES;
    g_vs_msg_drawn_lines = 1;
    draw_centered_lines_vs(MSG_MAP_POS(12, 15), 40);
    g_vs_current_msg_id = g_vs_current_msg_id + 1;
    draw_centered_lines_vs(MSG_MAP_POS(12, 23), 40);
    g_vs_msg_line_tiles = g_vs_msg_line_tiles << 1;
    g_vs_current_msg_id = VS_MSG_OPTIONS_MENU_FOOTER;
    message_draw_centered_line_vs(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_control_settings_text_vs(int message_id)
{
    volatile int li;
    volatile unsigned short sv;
    u8 num_items;
    int m, i;
    short* scr;

    g_vs_current_msg_id = message_id;
    g_vs_msg_box_open = 0;
    reset_globals_vs();

    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    g_vs_msg_bg2_next_tile = 0;

    {
        int* chr = (int*)((char*)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        li = 0;
        MI_CpuFill32(chr, li, MSG_GLYPH_CHAR_SIZE);
    }

    {
        char* scr0 = (char*)G2S_GetBG0ScrPtr();
        sv = MSG_BLANK_TILE;
        MI_CpuFill16(scr0, sv, MSG_SCREEN_SIZE);
    }

    message_draw_line_bg2_vs();
    num_items = g_vs_msg_line_width;
    m = MSG_PX_TO_TILES(num_items);
    scr = (short*)G2_GetBG2ScrPtr() + MSG_MAP_COLUMNS + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int v2 = m + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = (i + MSG_GLYPH_SECOND_BLOCK_TILE);
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v2++;
            i++;
        } while (i < m);
    }
    draw_centered_lines_vs(MSG_MAP_POS(5, 9), 112);

    g_vs_current_msg_id++;
    message_draw_line_bg2_vs();
    num_items = g_vs_msg_line_width;
    m = MSG_PX_TO_TILES(num_items);
    scr = (short*)G2_GetBG2ScrPtr() + 0x420 + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(num_items);
        int d = g_vs_msg_bg2_next_tile;
        int v1 = d - mm * 2 + MSG_GLYPH_SECOND_BLOCK_TILE;
        int v2 = d - mm + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = v1;
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    draw_centered_lines_vs(MSG_MAP_POS(10, 9), 112);

    g_vs_current_msg_id++;
    message_draw_line_bg2_vs();
    num_items = g_vs_msg_line_width;
    m = MSG_PX_TO_TILES(num_items);
    scr = (short*)G2_GetBG2ScrPtr() + 0x820 + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(num_items);
        int d = g_vs_msg_bg2_next_tile;
        int v1 = d - mm * 2 + MSG_GLYPH_SECOND_BLOCK_TILE;
        int v2 = d - mm + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = v1;
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    draw_centered_lines_vs(MSG_MAP_POS(15, 9), 112);

    g_vs_msg_line_tiles = (g_vs_msg_line_tiles << 1);
    g_vs_current_msg_id++;
    message_draw_centered_line_vs(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::draw_centered_lines_vs(int p0, int p1)
{
    int i;
    int index = g_vs_current_msg_id;
    char* base = (char*)g_vs_message_entries;
    int num_items = (u8)(p1 >> 3);

    g_vs_current_msg_entry = (int)(base + index * 8);
    g_vs_msg_text_cursor
            = (u8*)(g_vs_message_bank_base + (sizeof(TextBankHeader) + sizeof(TextDataSection))
                    + ((TextInfoSection*)g_vs_message_info_section)->section_size
                    + ((TextEntry*)(base + index * 8))->text_offset);
    g_vs_msg_state = MSG_STATE_IDLE;

    do {
        measure_line_vs(0);
        index = g_vs_current_msg_id;
        if (index == VS_MSG_EXTRA_TILES_A || index == VS_MSG_EXTRA_TILES_B) {
            volatile int li;
            g_vs_msg_line_indent = VS_MSG_INDENT_PX;
            num_items = (u8)((g_vs_msg_line_width + VS_MSG_INDENT_PX + MSG_TILE_PX_MASK) >> 3);
            {
                int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
                li = 0;
                MI_CpuFill32((void*)(cp + (g_vs_msg_line_tiles << 6)), li, num_items << 6);
            }
            {
                short* scr = (short*)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (num_items > 0) {
                    int v1 = (g_vs_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE;
                    int v2 = num_items + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[MSG_MAP_COLUMNS] = v2;
                        v1++;
                        v2++;
                        i++;
                    } while (i < num_items);
                }
            }
            DialogMessage::layout_line_vs();
            draw_line_vs(num_items);
            g_vs_msg_drawn_lines = 1;
            g_vs_msg_line_tiles = g_vs_msg_line_tiles + num_items;
            p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
        } else {
            volatile int li;
            g_vs_msg_line_indent = ((p1 - g_vs_msg_line_width) >> 1);
            {
                int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
                li = 0;
                MI_CpuFill32((void*)(cp + (g_vs_msg_line_tiles << 6)), li, num_items << 6);
            }
            {
                int v1, v2;
                short* scr = (short*)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (num_items > 0) {
                    v1 = (g_vs_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE;
                    v2 = num_items + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[MSG_MAP_COLUMNS] = v2;
                        v1++;
                        v2++;
                        i++;
                    } while (i < num_items);
                }
            }
            DialogMessage::layout_line_vs();
            draw_line_vs(num_items);
            g_vs_msg_drawn_lines = 1;
            g_vs_msg_line_tiles = g_vs_msg_line_tiles + num_items;
            p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
        }
    } while (g_vs_msg_state != MSG_STATE_WAIT_CLOSE);
    g_vs_msg_state = MSG_STATE_IDLE;
}

void message_draw_line_bg2_vs(void)
{
    volatile int li;
    int num_items;
    int index = g_vs_current_msg_id;
    char* base = (char*)g_vs_message_entries;
    g_vs_current_msg_entry = (int)(base + index * 8);
    g_vs_msg_text_cursor
            = (u8*)(g_vs_message_bank_base + (sizeof(TextBankHeader) + sizeof(TextDataSection))
                    + ((TextInfoSection*)g_vs_message_info_section)->section_size
                    + ((TextEntry*)(base + index * 8))->text_offset);
    DialogMessage::measure_line_vs((void*)1);
    g_vs_msg_line_indent = 0;
    num_items = (MSG_PX_TO_TILES(g_vs_msg_line_width)) << 6;
    {
        int cursor = (int)G2_GetBG2CharPtr() + ((g_vs_msg_bg2_next_tile + MSG_GLYPH_SECOND_BLOCK_TILE) << 5);
        li = 0;
        MI_CpuFill32((void*)cursor, li, num_items);
    }
    DialogMessage::draw_glyph_run_vs(1);
    g_vs_msg_bg2_next_tile = g_vs_msg_bg2_next_tile + (u8)((MSG_PX_TO_TILES(g_vs_msg_line_width)) << 1);
}

extern "C" void message_draw_centered_line_vs(int map_pos, int width)
{
    volatile int li;
    int num_items, i, oldc;
    short* scr;
    int index = g_vs_current_msg_id;
    char* base = (char*)g_vs_message_entries;
    g_vs_current_msg_entry = (int)(base + index * 8);
    g_vs_msg_text_cursor
            = (u8*)(g_vs_message_bank_base + (sizeof(TextBankHeader) + sizeof(TextDataSection))
                    + ((TextInfoSection*)g_vs_message_info_section)->section_size
                    + ((TextEntry*)(base + index * 8))->text_offset);
    DialogMessage::measure_line_vs((void*)1);
    oldc = g_vs_msg_line_width;
    g_vs_msg_line_indent = (((width << 3) - oldc) & 0xf) >> 1;
    g_vs_msg_line_width = oldc + g_vs_msg_line_indent;
    num_items = (MSG_PX_TO_TILES(g_vs_msg_line_width)) << 6;
    {
        int cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET + (g_vs_msg_line_tiles << 5);
        li = 0;
        MI_CpuFill32((void*)cursor, li, num_items);
    }
    {
        int map_addr = (u32)G2S_GetBG0ScrPtr() + map_pos * 2;
        scr = (short*)(map_addr + ((unsigned short)((width - (MSG_PX_TO_TILES(oldc))) >> 1)) * 2);
    }
    for (i = 0; i < MSG_PX_TO_TILES(g_vs_msg_line_width); i++) {
        scr[i] = g_vs_msg_line_tiles + MSG_GLYPH_FIRST_TILE + i;
        (&scr[i])[MSG_MAP_COLUMNS]
                = g_vs_msg_line_tiles + MSG_GLYPH_FIRST_TILE + MSG_PX_TO_TILES(g_vs_msg_line_width) + i;
    }
    DialogMessage::draw_glyph_run_vs(0);
    g_vs_msg_line_tiles = g_vs_msg_line_tiles + (u8)((MSG_PX_TO_TILES(g_vs_msg_line_width)) << 1);
}

void DialogMessage::display_pause_text_vs(unsigned short num_items)
{
    volatile int li;
    volatile unsigned short ls;
    int cursor, s;
    g_vs_current_msg_id = num_items;
    g_vs_msg_line_tiles = 0;
    g_vs_msg_draw_on_sub_bg0 = 1;
    cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)cursor, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    message_draw_centered_line_vs(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS);
    g_vs_current_msg_id = g_vs_current_msg_id + 1;
    message_draw_centered_line_vs(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS);
    g_vs_current_msg_id = 0x22;
    message_draw_centered_line_vs(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_dont_save_text_vs(unsigned short num_items)
{
    volatile int li;
    volatile unsigned short ls;
    int cursor, s;
    g_vs_msg_box_open = 0;
    reset_globals_vs();
    g_vs_msg_draw_on_sub_bg0 = 1;
    g_vs_msg_line_tiles = 0;
    cursor = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)cursor, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    g_vs_current_msg_id = num_items;
    draw_centered_lines_vs(MSG_MAP_POS(8, 5), 176);
    g_vs_current_msg_id = VS_MSG_YES;
    g_vs_msg_line_tiles = g_vs_msg_line_tiles << 1;
    message_draw_centered_line_vs(MSG_MAP_POS(20, 5), 10);
    g_vs_current_msg_id = g_vs_current_msg_id + 1;
    message_draw_centered_line_vs(MSG_MAP_POS(20, 17), 10);
}

void DialogMessage::reset_globals_vs(void)
{
    g_vs_msg_drawn_lines = 0;
    g_vs_msg_line_index = 0;
    g_vs_msg_page_scrolls = 0 * 0;
    g_vs_msg_state = MSG_STATE_LAYOUT;
    g_vs_msg_choice_mode = 0;
    g_vs_msg_choice_index = 0;
    g_vs_msg_choice_result = 0;
    g_vs_msg_append_to_line = 0;
    g_vs_msg_box_style = 0;
    g_vs_msg_draw_on_sub_bg0 = 0;
    g_vs_msg_line_tiles = 0;
    g_vs_msg_line_indent = 0;
}

void DialogMessage::open_message_vs(int msgID)
{
    u16* scr;
    s32 i;
    s32 cols;
    s32 last;
    u8 t;
    volatile s32 li;
    volatile u16 ls;

    if (((TextInfoSection*)g_vs_message_info_section)->message_count <= (u16)msgID) {
        return;
    }

    g_vs_current_msg_id = msgID;
    reset_globals_vs();

    g_vs_msg_box_open = 1;
    g_vs_msg_box_win_left = MSG_BOX_OPEN_FROM_X;
    g_vs_msg_box_win_top = MSG_BOX_OPEN_FROM_Y;
    g_vs_msg_box_style = 0;
    g_vs_current_msg_entry = (int)((char*)g_vs_message_entries + g_vs_current_msg_id * 8);
    g_vs_msg_text_cursor
            = (u8*)(g_vs_message_bank_base + (sizeof(TextBankHeader) + sizeof(TextDataSection))
                    + ((TextInfoSection*)g_vs_message_info_section)->section_size
                    + ((TextEntry*)((char*)g_vs_message_entries + g_vs_current_msg_id * 8))->text_offset);
    g_vs_msg_line_tiles = ((((TextEntry*)g_vs_current_msg_entry)->width + MSG_TILE_PX_MASK) / MSG_TILE_PX);
    g_vs_msg_box_center_x = MSG_SCREEN_CENTER_X;
    g_vs_msg_box_left = (((MSG_MAP_COLUMNS - (g_vs_msg_line_tiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
    g_vs_msg_box_center_y = 0x63;
    g_vs_msg_box_top = (0x64 - (((((TextEntry*)g_vs_current_msg_entry)->line_count * 2 + 1) * 8) / 2));
    g_vs_msg_box_win_left = MSG_SCREEN_CENTER_X;
    g_vs_msg_box_win_top = 0x63;
    g_vs_msg_open_anim_step = 0;
    g_vs_msg_line_indent = 0;
    g_next_actor_update_mask |= 0x800000;

    {
        void* cursor = (char*)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li = 0;
        MI_CpuFill32(cursor, li, MSG_GLYPH_CHAR_SIZE_EXTENDED);
    }

    {
        void* s = G2_GetBG3ScrPtr();
        ls = 0x37f;
        MI_CpuFill16(s, ls, MSG_SCREEN_SIZE);
    }

    scr = (u16*)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1);
    set_bg3_offset(-g_vs_msg_box_left, 4 - g_vs_msg_box_top);

    i = 0;
    cols = g_vs_msg_line_tiles;
    if ((cols * (((TextEntry*)g_vs_current_msg_entry)->line_count) * 2) > 0) {
        last = cols - 1;
        do {
            s32 rem = i % cols;
            scr[rem] = (i + MSG_GLYPH_FIRST_TILE);
            if (last == rem) {
                scr += MSG_MAP_COLUMNS;
            }
            i++;
        } while (i < (cols * (((TextEntry*)g_vs_current_msg_entry)->line_count) * 2));
    }

    t = g_vs_msg_state;
    if (t < MSG_STATE_FIRST_WAITING) {
        do {
            update_vs();
            t = g_vs_msg_state;
        } while (t < MSG_STATE_FIRST_WAITING);
    }
    g_vs_msg_state_after_open = t;

    G2_SetBlendBrightness((g_main_screen_layers ^ DISPLAY_LAYER_OBJ) | GX_BLEND_PLANEMASK_BD, -8);

    G2_SetWnd0InsidePlane(g_main_screen_layers | GX_WND_PLANEMASK_BG3, 1);
    G2_SetWndOutsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0
    );
    G2_SetWnd0Position(
            g_vs_msg_box_win_left,
            g_vs_msg_box_win_top,
            g_vs_msg_box_center_x * 2 - g_vs_msg_box_win_left + 1,
            g_vs_msg_box_center_y * 2 - g_vs_msg_box_win_top + 1
    );

    g_vs_msg_state = MSG_STATE_IDLE;
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(g_main_screen_layers);
}

enum LoadFont3DArchivedFile {
    ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN = 0x980d,
    ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN = 0x980e,
};

void load_font3_d(void)
{
    void* font_chars;
    void* large_font_chars;

    font_chars = load_file(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN);
    MI_CpuCopy32(font_chars, G2_GetBG3CharPtr(), 0x4000);

    large_font_chars = load_file(ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN);
    decompress_lz16(large_font_chars, (u8*)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET);

    deallocate(large_font_chars);
    deallocate(font_chars);

    DialogMessage::load_text_vs();

    g_vs_msg_box_open = 0;
    g_vs_current_msg_id = -1;
}

void DialogMessage::load_text_vs()
{
    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        g_vs_message_bank_base = (int)&s_vs_messages_spanish;
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        g_vs_message_bank_base = (int)&s_vs_messages_italian;
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        g_vs_message_bank_base = (int)&s_vs_messages_german;
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        g_vs_message_bank_base = (int)&s_vs_messages_french;
    } else {
        g_vs_message_bank_base = (int)&s_vs_messages_english;
    }
    DialogMessage::set_text_globals_vs();
}
