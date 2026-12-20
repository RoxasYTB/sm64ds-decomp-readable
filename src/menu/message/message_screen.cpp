#pragma defer_codegen off
#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "menu/message/message_screen.h"
#include "game/game_mode.h"
#include "nitro/gx/gx_2d.h"
#include "engine/save/save_file.h"
#include "game/stage/stage_scene.h"
#include "audio/sound_player.h"
#include "menu/message/message_text_bank.h"
#include "menu/message/language_ids.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/gx/gx_display.h"
#include "audio/sound_ids.h"

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;

u8 g_msg_box_win_top;
u8 g_msg_box_left;
u8 g_msg_saving;
u8 g_msg_box_win_left;
u8 g_msg_line_indent;
u8 g_msg_box_open;
u8 g_msg_dialogue_active;
u8 g_msg_draw_on_sub_bg0;
u8 g_msg_script_close_request;
u8 g_msg_closing;
u8 g_msg_bg2_next_tile;
u8 g_msg_pen_x_in_tile;
u8 g_msg_auto_close_timer;
u8 g_msg_open_anim_step;
u8 g_msg_choice_result;
u8 g_msg_choice_line;
u8 g_msg_choice_index;
u8 g_msg_drawing_credits;
u8 g_msg_choice_mode;
u8 g_loaded_font_kind;
u8 g_msg_page_scrolls;
u8 g_msg_scroll_step;
u8 g_msg_char_count;
u8 g_msg_line_tiles;
u8 g_msg_state_after_open;
u8 g_msg_line_width;
u8 g_msg_line_index;
u8 g_msg_append_to_line;
u8 g_msg_state;
u8 g_msg_drawn_lines;

u8 g_msg_box_style;
u8 g_msg_box_center_y;
u8 g_msg_box_top;
u8 g_msg_box_center_x;
s16 g_current_msg_id;
s16 g_msg_choice_touch_anchor_y;
s16 g_msg_choice_touch_drag_y;
u16 g_msg_credit_line_tile;

u8 g_msg_choice_positions[4];

int g_message_bank_header;
int g_message_data_section;
u8* g_current_msg_entry;
int g_msg_text_cursor;
void* g_msg_font_work_buffer;
int g_message_bank_base;
int g_msg_text_code_index;
s32 g_msg_glyph_count;
TextEntry* g_message_entries;
TextInfoSection* g_message_info_section;
u8 g_msg_char_widths[0x3c];
s32 g_msg_glyph_buffer[0x3c0];
extern u8 s_digit_glyphs[];
extern u8 s_small_font_glyph_widths[];
extern u8 g_level_clear_screen_active;
extern u8 g_current_star_id;
extern u8 g_collected_star_id;
extern u8 g_game_mode;
extern s32 g_running_kuppa_script;
extern s8 g_next_sublevel;
extern u32 g_next_actor_update_mask;
extern s32 g_frame_step;
extern "C" {
extern void set_bg1_offset(int a, int b);
extern void set_bg3_offset(int a, int b);
extern void set_sub_bg1_offset(int a, int b);
}

extern int is_star_collected(s32 course_id, s32 star_id);
extern "C" int sublevel_to_level(int i);
extern "C" {
extern int get_owner_language(void);
extern void* load_file(int handle);
extern void* mg_get_work_buffer(void);
extern int load_file_at(int handle, void* dest);
extern void deallocate(void* ptr);
extern void decompress_lz16(void* src, void* dst);
}

namespace Audio {
int change_music_volume(u32 a, s32 b);
}

void load_controller_mode_text(int message_id);
void message_draw_line_bg2(void);
extern "C" void message_draw_centered_line(int map_pos, int width);

void DialogMessage::set_text_globals()
{
    int bank_base = g_message_bank_base;
    int info_section = bank_base + MSG_BANK_INFO_OFFSET;
    g_message_bank_header = bank_base;
    g_message_info_section = (TextInfoSection*)info_section;
    int data_section = info_section + ((TextInfoSection*)info_section)->section_size;
    g_message_data_section = data_section;
    g_message_entries
            = (TextEntry*)((u8*)bank_base + sizeof(TextBankHeader) + sizeof(TextInfoSection));
}

void dScStage_c::update_message()
{
    if (g_msg_box_open == 0)
        return;

    if (DialogMessage::update_window()) {
        if (g_msg_saving == 0) {
            DialogMessage::refresh_frame();
            return;
        }

        if (g_current_msg_id == MSG_SAVING) {
            if (g_msg_auto_close_timer == MSG_SAVE_AUTO_CLOSE_FRAMES) {
                SaveImage::save_current_file();
            }
            if (g_msg_auto_close_timer != 0) {
                g_msg_auto_close_timer -= g_frame_step;
                if (g_msg_auto_close_timer == 0) {
                    g_msg_closing = 1;
                }
            }
            return;
        }

        if (g_msg_auto_close_timer != 0) {
            g_msg_auto_close_timer -= g_frame_step;
            if (g_msg_auto_close_timer == 0) {
                g_msg_closing = 1;
            }
        }
        return;
    }

    if (g_msg_saving != 0) {
        if (g_msg_box_open != 0)
            return;
        if (g_current_msg_id != MSG_SAVING) {
            g_msg_saving = 0;
            return;
        }
        DialogMessage::display_saving(MSG_SAVED);
    }
}

void DialogMessage::display_boot_confirm_text(int arg)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    g_current_msg_id = arg;
    draw_centered_lines(
            g_current_msg_id == MSG_ERASE_ALL_CONFIRM ? MSG_MAP_POS(8, 5) : MSG_MAP_POS(6, 5), 176
    );
    g_current_msg_id = MSG_YES;
    g_msg_line_tiles = g_msg_line_tiles << 1;
    message_draw_centered_line(MSG_MAP_POS(20, 5), 10);
    g_current_msg_id = g_current_msg_id + 1;
    message_draw_centered_line(MSG_MAP_POS(20, 17), 10);
}

void DialogMessage::display_save_status_text(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    g_current_msg_id = n;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    g_msg_bg2_next_tile = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    draw_centered_lines(MSG_MAP_POS(8, 9), 112);
}

void DialogMessage::display_game_over_text(short a0)
{
    volatile unsigned short v;
    volatile int z;
    g_current_msg_id = a0;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    g_msg_bg2_next_tile = 0;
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
    message_draw_centered_line(MSG_MAP_POS(8, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = MSG_GAME_OVER + 1;
    message_draw_centered_line(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_level_clear_text(u16 msgID, u8 course)
{
    draw_course_title(course);
    g_current_msg_id = msgID;
    g_msg_draw_on_sub_bg0 = 1;
    display_three_lines(1);
}

void DialogMessage::display_centered_message(int msgID)
{
    g_current_msg_id = msgID;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    draw_centered_lines(MSG_MAP_POS(6, 15), 104);
}

void DialogMessage::display_options_menu_text(s16 n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    display_centered_message(n);
    g_current_msg_id = MSG_OPTIONS_MENU_LINES;
    g_msg_drawn_lines = 1;
    draw_centered_lines(MSG_MAP_POS(12, 15), 40);
    g_current_msg_id = g_current_msg_id + 1;
    draw_centered_lines(MSG_MAP_POS(12, 23), 40);
    g_msg_line_tiles = g_msg_line_tiles << 1;
    g_current_msg_id = MSG_OPTIONS_MENU_FOOTER;
    message_draw_centered_line(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
}

void load_controller_mode_text(int message_id)
{
    u8 n;
    int m, i;
    short* scr;

    g_current_msg_id = message_id;
    g_msg_box_open = 0;
    DialogMessage::reset_globals();

    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    g_msg_bg2_next_tile = 0;
    message_draw_line_bg2();

    n = g_msg_line_width;
    m = MSG_PX_TO_TILES(n);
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

    g_current_msg_id++;
    message_draw_line_bg2();
    n = g_msg_line_width;
    m = MSG_PX_TO_TILES(n);
    scr = (short*)G2_GetBG2ScrPtr() + 0x420 + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = g_msg_bg2_next_tile;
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

    g_current_msg_id++;
    message_draw_line_bg2();
    n = g_msg_line_width;
    m = MSG_PX_TO_TILES(n);
    scr = (short*)G2_GetBG2ScrPtr() + 0x820 + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = g_msg_bg2_next_tile;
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
}

void DialogMessage::display_controller_mode_text(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    g_current_msg_id = n;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    g_msg_bg2_next_tile = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    draw_centered_lines(MSG_MAP_POS(5, 9), 112);
    g_current_msg_id = g_current_msg_id + 1;
    draw_centered_lines(MSG_MAP_POS(10, 9), 112);
    g_current_msg_id = g_current_msg_id + 1;
    draw_centered_lines(MSG_MAP_POS(15, 9), 112);
    g_msg_line_tiles = g_msg_line_tiles << 1;
    g_current_msg_id = g_current_msg_id + 1;
    message_draw_centered_line(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::draw_centered_lines(int p0, int p1)
{
    volatile int li;
    int i;
    int idx = g_current_msg_id;
    char* base = (char*)g_message_entries;
    int n = (u8)(p1 >> 3);
    g_current_msg_entry = (u8*)(base + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)(base + idx * 8))->text_offset;
    g_msg_state = MSG_STATE_IDLE;
    do {
        measure_line(0);
        g_msg_line_indent = (p1 - g_msg_line_width) >> 1;
        {
            int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            li = 0;
            MI_CpuFill32((void*)(cp + (g_msg_line_tiles << 6)), li, n << 6);
        }
        {
            short* scr = (short*)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
            for (i = 0; i < n; i++) {
                scr[i] = (g_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE + i;
                (scr + i)[MSG_MAP_COLUMNS] = n + ((g_msg_line_tiles << 1) + MSG_GLYPH_FIRST_TILE) + i;
            }
        }
        DialogMessage::layout_line();
        draw_line(n);
        g_msg_drawn_lines = 1;
        g_msg_line_tiles = g_msg_line_tiles + n;
        p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
    } while (g_msg_state != MSG_STATE_WAIT_CLOSE);
    g_msg_state = MSG_STATE_IDLE;
}

void message_draw_line_bg2(void)
{
    volatile int li;
    int n;
    int idx = g_current_msg_id;
    char* base = (char*)g_message_entries;
    g_current_msg_entry = (u8*)(base + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)(base + idx * 8))->text_offset;
    DialogMessage::measure_line(1);
    g_msg_line_indent = 0;
    n = (MSG_PX_TO_TILES(g_msg_line_width)) << 6;
    {
        int p = (int)G2_GetBG2CharPtr() + ((g_msg_bg2_next_tile + MSG_GLYPH_SECOND_BLOCK_TILE) << 5);
        li = 0;
        MI_CpuFill32((void*)p, li, n);
    }
    DialogMessage::draw_glyph_run(1);
    g_msg_bg2_next_tile = g_msg_bg2_next_tile + (u8)((MSG_PX_TO_TILES(g_msg_line_width)) << 1);
}

extern "C" void message_draw_centered_line(int map_pos, int width)
{
    volatile int zero;
    int bytes;
    u8* p;
    int i;
    int idx = g_current_msg_id;
    char* base = (char*)g_message_entries;
    u16* map;
    int col;
    int old;

    g_current_msg_entry = (u8*)(base + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)(base + idx * 8))->text_offset;
    DialogMessage::measure_line(1);
    old = g_msg_line_width;
    g_msg_line_indent = ((width * 8 - old) & 0xf) >> 1;
    g_msg_line_width = old + g_msg_line_indent;
    bytes = MSG_PX_TO_TILES(g_msg_line_width) * 0x40;
    p = (u8*)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET + (g_msg_line_tiles << 5);
    col = width - MSG_PX_TO_TILES(old);
    zero = 0;
    MI_CpuFill32(p, zero, bytes);
    map = (u16*)G2S_GetBG0ScrPtr() + map_pos + (u16)(col >> 1);
    for (i = 0; i < MSG_PX_TO_TILES(g_msg_line_width); i++) {
        map[i] = g_msg_line_tiles + MSG_GLYPH_FIRST_TILE + i;
        (&map[i])[MSG_MAP_COLUMNS]
                = g_msg_line_tiles + MSG_GLYPH_FIRST_TILE + MSG_PX_TO_TILES(g_msg_line_width) + i;
    }

    DialogMessage::draw_glyph_run(0);
    g_msg_line_tiles += (u8)(MSG_PX_TO_TILES(g_msg_line_width) * 2);
}

void DialogMessage::draw_course_title(u32 course)
{
    u16 tile = MSG_GLYPH_FIRST_TILE;
    u16 map_pos = MSG_MAP_POS(4, 0);
    volatile u16 blank;
    volatile s32 zero;
    volatile s32 zero_glyphs;

    g_msg_box_open = 0;
    reset_globals();
    g_msg_line_tiles = 0;
    g_msg_line_indent = 0;

    {
        void* pa = (char*)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(pa, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void* pb = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(pb, blank, MSG_SCREEN_SIZE);
    }
    set_bg3_offset(0, 0);

    if (course < MSG_NUM_MAIN_COURSES) {
        TextEntry* ep = &g_message_entries[MSG_COURSE_LABEL];
        s32 base;
        s32 num;
        s32 n;
        s32 i;
        u16* p;

        g_current_msg_entry = (u8*)ep;
        base = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size;
        g_msg_text_cursor = base + ep->text_offset;
        DialogMessage::layout_line();
        DialogMessage::add_char(MSG_CHAR_SPACER);

        num = (u8)(course + 1);
        if (num / 10 != 0)
            DialogMessage::add_char(s_digit_glyphs[num / 10]);
        DialogMessage::add_char(s_digit_glyphs[num % 10]);

        g_msg_line_tiles = MSG_PX_TO_TILES(g_msg_line_width);
        draw_line(g_msg_line_tiles);
        g_msg_drawn_lines = 1;
        n = g_msg_line_tiles;
        p = (u16*)G2_GetBG3ScrPtr() + (map_pos + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
        map_pos += MSG_MAP_COLUMNS * 2;
        tile += (u16)(n * 2);
    }

    if (g_level_clear_screen_active != 0 && course < MSG_FIRST_SECRET_COURSE
        || g_level_clear_screen_active == 0) {
        s32 n;
        s32 t;
        u16* p;
        s32 i;

        if (g_level_clear_screen_active != 0 && course >= MSG_NUM_MAIN_COURSES)
            map_pos = MSG_MAP_POS(8, 0);
        else if (course >= MSG_NUM_MAIN_COURSES)
            map_pos = MSG_MAP_POS(10, 0);

        g_msg_line_indent = 0;
        g_msg_char_count = 0;
        g_current_msg_entry = (u8*)((char*)g_message_entries + (course + MSG_COURSE_NAMES) * 8);
        {
            s32 sum = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
                    + ((TextEntry*)((char*)g_message_entries + (course + MSG_COURSE_NAMES) * 8))
                              ->text_offset;
            g_msg_text_cursor = sum;
            g_msg_text_cursor += MSG_COURSE_NAME_SKIP_BYTES;
        }
        DialogMessage::layout_line();

        n = (u8)(MSG_PX_TO_TILES(g_msg_line_width));
        draw_line(n);
        p = (u16*)G2_GetBG3ScrPtr() + (map_pos + ((MSG_MAP_COLUMNS - n) >> 1));

        i = 0;
        if (i < n) {
            t = tile;
            do {
                p[i] = t;
                (p + i)[MSG_MAP_COLUMNS] = (n + t);
                t++;
                i++;
            } while (i < n);
        }
        g_msg_line_tiles += n;
        g_msg_drawn_lines = 1;
        tile += (u16)(n * 2);
        map_pos += MSG_MAP_COLUMNS * 2;
    }

    if (course < MSG_NUM_MAIN_COURSES
        || g_level_clear_screen_active != 0
                && (course < MSG_NUM_MAIN_COURSES || course >= MSG_FIRST_SECRET_COURSE)) {
        s32 n;
        s32 t;
        u16* p;
        s32 i;

        zero_glyphs = 0;
        g_msg_line_indent = 0;
        g_msg_pen_x_in_tile = 0;
        g_msg_glyph_count = 0;
        g_msg_char_count = 0;
        g_msg_line_width = 0;
        MI_CpuFill32(g_msg_glyph_buffer, zero_glyphs, sizeof(g_msg_glyph_buffer));
        g_msg_append_to_line = 1;
        if (is_star_collected(course, g_current_star_id) || g_level_clear_screen_active != 0)
            DialogMessage::add_char(MSG_CHAR_STAR);
        else
            DialogMessage::add_char(MSG_CHAR_STAR_EMPTY);
        g_msg_line_indent += s_small_font_glyph_widths[MSG_CHAR_STAR];
        DialogMessage::add_char(MSG_CHAR_SPACER);
        g_msg_line_indent += s_small_font_glyph_widths[MSG_CHAR_SPACER];
        if (course < MSG_NUM_MAIN_COURSES) {
            if (g_level_clear_screen_active != 0) {
                s32 off = course * MSG_STARS_PER_COURSE + MSG_STAR_NAMES;
                g_current_msg_entry = (u8*)&g_message_entries[off + g_collected_star_id];
            } else {
                s32 off = course * MSG_STARS_PER_COURSE + MSG_STAR_NAMES;
                g_current_msg_entry = (u8*)&g_message_entries[off + g_current_star_id];
            }
            map_pos = MSG_MAP_POS(10, 0);
        } else {
            g_current_msg_entry = (u8*)&g_message_entries[MSG_STAR_LINE_NON_MAIN];
            map_pos = MSG_MAP_POS(8, 0);
        }
        {
            s32 base = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size;
            g_msg_text_cursor = base + ((TextEntry*)g_current_msg_entry)->text_offset;
        }
        DialogMessage::layout_line();
        g_msg_line_indent = 0;

        n = (u8)(MSG_PX_TO_TILES(g_msg_line_width));
        draw_line(n);
        p = (u16*)G2_GetBG3ScrPtr() + (map_pos + ((MSG_MAP_COLUMNS - n) >> 1));
        i = 0;
        if (i < n) {
            t = tile;
            do {
                p[i] = t;
                (p + i)[MSG_MAP_COLUMNS] = (n + t);
                t++;
                i++;
            } while (i < n);
        }
        g_msg_line_tiles += n;
        g_msg_drawn_lines = 1;
        tile += (u16)(n * 2);
        map_pos += MSG_MAP_COLUMNS * 2;
    }

    if (g_level_clear_screen_active != 0) {
        s32 n;
        u16* p;
        s32 i;

        if (course < MSG_NUM_MAIN_COURSES || course >= MSG_FIRST_SECRET_COURSE)
            g_current_msg_entry = (u8*)&g_message_entries[MSG_CLEAR_LINE];
        else
            g_current_msg_entry = (u8*)&g_message_entries[MSG_CLEAR_LINE_BOWSER_EX];
        g_msg_append_to_line = 0;
        {
            s32 base = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size;
            g_msg_text_cursor = base + ((TextEntry*)g_current_msg_entry)->text_offset;
        }
        DialogMessage::layout_line();

        n = (u8)(MSG_PX_TO_TILES(g_msg_line_width));
        draw_line(n);
        p = (u16*)G2_GetBG3ScrPtr() + (map_pos + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
        g_msg_line_tiles += n;
        g_msg_drawn_lines = 1;
        return;
    }

    if (course >= MSG_NUM_MAIN_COURSES)
        return;

    g_msg_append_to_line = 0;
    {
        TextEntry* ep = &g_message_entries[MSG_COURSE_SUBTITLE];
        s32 base;
        s32 n;
        u16* p;
        s32 i;

        g_current_msg_entry = (u8*)ep;
        base = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size;
        g_msg_text_cursor = base + ep->text_offset;
        DialogMessage::layout_line();

        n = (u8)(MSG_PX_TO_TILES(g_msg_line_width));
        draw_line(n);
        p = (u16*)G2_GetBG3ScrPtr() + ((u16)(map_pos + MSG_MAP_COLUMNS * 2) + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
    }
}

void DialogMessage::display_pause_text(unsigned short n, unsigned char b)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    draw_course_title(b);
    g_current_msg_id = n;
    g_msg_line_tiles = 0;
    g_msg_draw_on_sub_bg0 = 1;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    message_draw_centered_line(MSG_MAP_POS(4, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = g_current_msg_id + 1;
    message_draw_centered_line(MSG_MAP_POS(19, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = g_current_msg_id + 1;
    message_draw_centered_line(MSG_MAP_POS(9, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = MSG_PAUSE_TEXT_C;
    message_draw_centered_line(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_dont_save_text(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    g_current_msg_id = n;
    draw_centered_lines(MSG_MAP_POS(8, 5), 176);
    g_current_msg_id = MSG_YES;
    g_msg_line_tiles = g_msg_line_tiles << 1;
    message_draw_centered_line(MSG_MAP_POS(20, 5), 10);
    g_current_msg_id = g_current_msg_id + 1;
    message_draw_centered_line(MSG_MAP_POS(20, 17), 10);
}

void DialogMessage::display_three_lines(int arg)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    if (arg == 0) {
        message_draw_centered_line(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS);
        g_current_msg_id = g_current_msg_id + 1;
        message_draw_centered_line(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS);
        g_current_msg_id = g_current_msg_id + 1;
        message_draw_centered_line(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS);
    } else {
        message_draw_centered_line(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS);
        g_current_msg_id = g_current_msg_id + 1;
        message_draw_centered_line(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS);
        g_current_msg_id = g_current_msg_id + 1;
        message_draw_centered_line(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS);
    }
}

void DialogMessage::display_save_menu_text(u16 msgID)
{
    g_current_msg_id = msgID;
    g_msg_box_open = 0;
    reset_globals();
    g_msg_line_tiles = 0;
    g_msg_draw_on_sub_bg0 = 1;
    display_three_lines(0);
}

void DialogMessage::display_text(int t)
{
    volatile int li;
    volatile unsigned short ls;
    int idx;
    int p, s;
    int i;
    u16* map;
    int cnt, map_pos;
    int base;

    g_current_msg_id = t;
    g_msg_box_open = 0;
    reset_globals();

    base = g_message_bank_base;
    idx = g_current_msg_id;
    g_msg_box_style = 1;
    g_msg_drawn_lines = 0;
    g_msg_draw_on_sub_bg0 = 0;
    g_msg_line_tiles = 0;
    g_current_msg_entry = (u8*)((char*)g_message_entries + idx * 8);
    g_msg_text_cursor = base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)g_message_entries + idx * 8))->text_offset;

    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);

    if (t != MSG_STAR_NAMES) {
        measure_line(0);
        g_msg_line_tiles = (MSG_PX_TO_TILES(g_msg_line_width));
        g_msg_line_indent = 0;
        map_pos = MSG_MAP_POS(8, 7);
    } else {
        g_msg_text_cursor += MSG_COURSE_NAME_SKIP_BYTES;
        measure_line(0);
        g_msg_line_indent = ((176 - g_msg_line_width) >> 1);
        g_msg_line_tiles = 22;
        g_msg_pen_x_in_tile = g_msg_line_indent & MSG_TILE_PX_MASK;
        map_pos = MSG_MAP_POS(8, 5);
    }

    map = (u16*)G2_GetBG3ScrPtr() + map_pos;
    cnt = g_msg_line_tiles;
    for (i = 0; i < cnt; i++) {
        u16* lower = map + MSG_MAP_COLUMNS;
        map[i] = (i + MSG_GLYPH_FIRST_TILE);
        lower[i] = (i + MSG_GLYPH_FIRST_TILE + cnt);
    }

    layout_line();
    draw_line(g_msg_line_tiles);
}

void DialogMessage::show_text_box(unsigned int msg)
{
    volatile int li;
    volatile unsigned short ls;
    volatile int li2;
    volatile unsigned short ls2;
    int p, s;
    g_msg_box_open = 0;
    reset_globals();
    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);
    display_text(msg);
    g_current_msg_id = MSG_PAUSE_TEXT_A;
    g_msg_box_style = 0;
    g_msg_draw_on_sub_bg0 = 1;
    g_msg_line_tiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li2 = 0;
    MI_CpuFill32((void*)p, li2, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls2 = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls2, MSG_SCREEN_SIZE);
    message_draw_centered_line(MSG_MAP_POS(5, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = MSG_PAUSE_TEXT_B;
    message_draw_centered_line(MSG_MAP_POS(10, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = MSG_PAUSE_TEXT_C;
    message_draw_centered_line(MSG_MAP_POS(15, 0), MSG_MAP_COLUMNS);
    g_current_msg_id = MSG_PAUSE_TEXT_D;
    message_draw_centered_line(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS);
}

void DialogMessage::display_star_name_for_star_select(unsigned int msg)
{
    volatile int li;
    int p;
    int idx;
    u16* q;
    int i;

    g_current_msg_id
            = (msg + (sublevel_to_level(g_next_sublevel) * MSG_STARS_PER_COURSE + (MSG_STAR_NAMES + 1)));
    g_msg_box_open = 0;
    reset_globals();

    idx = g_current_msg_id;
    g_msg_drawn_lines = 2;
    g_msg_box_style = 1;
    g_current_msg_entry = (u8*)((char*)g_message_entries + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)g_message_entries + idx * 8))->text_offset;
    measure_line(0);

    g_msg_line_indent = (MSG_SCREEN_WIDTH - g_msg_line_width) / 2;
    g_msg_line_tiles = MSG_MAP_COLUMNS;

    p = (int)G2_GetBG3CharPtr() + 0x5000;
    li = 0;
    MI_CpuFill32((void*)p, li, 0x800);

    q = (u16*)G2_GetBG3ScrPtr() + 0xc0;
    for (i = 0; i < 64; i++) {
        q[i] = (i + MSG_GLYPH_SECOND_BLOCK_TILE);
    }

    layout_line();
    draw_line(g_msg_line_tiles);
}

void DialogMessage::display_course_name_for_star_select(u32 base)
{
    volatile unsigned short blank;
    volatile int zero;
    volatile int zero2;
    int idx;
    int sum;
    u16* map;
    int i;
    int j;

    g_current_msg_id = (base + MSG_COURSE_NAMES);
    g_msg_box_open = 0;
    reset_globals();

    idx = g_current_msg_id;
    g_current_msg_entry = (u8*)((char*)g_message_entries + idx * 8);
    sum = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)g_message_entries + idx * 8))->text_offset;
    g_msg_text_cursor = sum;
    g_msg_text_cursor += MSG_COURSE_NAME_SKIP_BYTES;
    measure_line(0);

    g_msg_line_indent = ((MSG_SCREEN_WIDTH - g_msg_line_width) / 2);
    g_msg_line_tiles = MSG_MAP_COLUMNS;

    {
        void* chars = (char*)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(chars, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void* scr = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(scr, blank, MSG_SCREEN_SIZE);
    }

    if (g_current_msg_id >= MSG_COURSE_NAMES + MSG_NUM_MAIN_COURSES) {
        g_msg_box_style = 0;
        map = (u16*)G2_GetBG3ScrPtr() + 0x200;
    } else {
        g_msg_box_style = 1;
        map = (u16*)G2_GetBG3ScrPtr() + 0x260;
    }
    for (i = 0; i < 64; i++)
        map[i] = i + MSG_GLYPH_FIRST_TILE;

    set_sub_bg1_offset(0, 0);
    layout_line();
    draw_line(g_msg_line_tiles);

    if (g_current_msg_id >= MSG_COURSE_NAMES + MSG_NUM_MAIN_COURSES)
        return;

    g_msg_drawn_lines = 1;
    {
        TextEntry* e = &g_message_entries[MSG_COURSE_SUBTITLE];
        g_current_msg_entry = (u8*)e;
        sum = g_message_bank_base + MSG_BANK_TEXT_OFFSET;
        sum += g_message_info_section->section_size;
        sum += e->text_offset;
        g_msg_text_cursor = sum;
    }
    measure_line(0);

    g_msg_line_indent = ((210 - g_msg_line_width) / 2);
    g_msg_line_tiles = MSG_MAP_COLUMNS;

    {
        void* chars = (u8*)G2_GetBG3CharPtr() + 0x4800;
        zero2 = 0;
        MI_CpuFill32(chars, zero2, 0x800);
    }

    map = (u16*)G2_GetBG3ScrPtr() + 0x120;
    for (j = 0; j < 64; j++)
        map[j] = j + 0x240;

    layout_line();
    draw_line(g_msg_line_tiles);
}

void DialogMessage::reset_globals(void)
{
    g_msg_drawn_lines = 0;
    g_msg_line_index = 0;
    g_msg_page_scrolls = 0;
    g_msg_choice_mode = 0;
    g_msg_state = MSG_STATE_LAYOUT;
    g_msg_choice_index = 0;
    g_msg_choice_result = 0;
    g_msg_append_to_line = 0;
    g_msg_box_style = 0;
    g_msg_draw_on_sub_bg0 = 0;
    g_msg_saving = 0;
    g_msg_auto_close_timer = 0;
    g_msg_line_tiles = 0;
    g_msg_line_indent = 0;
    g_msg_script_close_request = 0;
    g_msg_drawing_credits = 0;
    g_msg_closing = 0;
}

void DialogMessage::display_saving(unsigned short n)
{
    volatile int zero;
    volatile unsigned short blank;
    u16* map;
    int i;
    int cols;
    int rem;
    int idx;
    unsigned tiles;
    TextEntry* base;
    TextEntry* entry;

    g_current_msg_id = n;
    reset_globals();

    g_msg_auto_close_timer = MSG_SAVE_AUTO_CLOSE_FRAMES;
    g_msg_box_open = 1;
    g_msg_saving = 1;
    g_msg_box_win_left = MSG_BOX_OPEN_FROM_X;
    g_msg_box_win_top = MSG_BOX_OPEN_FROM_Y;
    g_msg_box_style = 0;
    sound_play_bank2_2_d(NCS_SE_SYS_WIN_OPEN);

    idx = g_current_msg_id;
    base = g_message_entries;
    entry = (TextEntry*)((char*)base + idx * 8);
    g_current_msg_entry = (u8*)entry;
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)base + idx * 8))->text_offset;

    tiles = entry->width / 8;
    g_msg_line_tiles = ((int)(tiles * 9 + 7) / 8);
    g_msg_box_left = ((MSG_MAP_COLUMNS - (g_msg_line_tiles + MSG_BOX_BORDER_TILES)) / 2 * 8);
    g_msg_box_center_x = MSG_SCREEN_CENTER_X;
    g_msg_box_center_y = 0x43;
    g_msg_box_top = (0x44 - (entry->line_count * 2 + 1) * 8 / 2);
    g_msg_box_win_left = MSG_SCREEN_CENTER_X;
    g_msg_box_win_top = 0x43;
    g_msg_open_anim_step = 0;
    g_msg_line_indent = 0;

    {
        void* chars = (u8*)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(chars, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void* scr = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(scr, blank, MSG_SCREEN_SIZE);
    }

    map = (u16*)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1);
    set_bg3_offset(-g_msg_box_left, 4 - g_msg_box_top);

    cols = g_msg_line_tiles;
    for (i = 0; i < cols * ((TextEntry*)g_current_msg_entry)->line_count * 2; i++) {
        rem = i % cols;
        map[rem] = (u16)(i + MSG_GLYPH_FIRST_TILE);
        if (cols - 1 == rem)
            map += MSG_MAP_COLUMNS;
    }

    while (g_msg_state < MSG_STATE_FIRST_WAITING)
        DialogMessage::refresh_frame();

    {
        int b = g_main_screen_layers | GX_BLEND_PLANEMASK_BD;
        g_next_actor_update_mask |= 0x80000000u;
        G2_SetBlendBrightness(b, -8);
    }

    {
        u8 planes = g_main_screen_layers;
        G2_SetWnd0InsidePlane(planes | GX_WND_PLANEMASK_BG3, 1);
        G2_SetWndOutsidePlane(
                GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0
        );
    }

    G2_SetWnd0Position(
            g_msg_box_win_left,
            g_msg_box_win_top,
            g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
            g_msg_box_center_y * 2 - g_msg_box_win_top + 1
    );
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(g_main_screen_layers);
}

void DialogMessage::close_demo_message(void)
{
    g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
}

void DialogMessage::display_credit_text(int arg)
{
    volatile int zero;
    volatile int line_zero;
    int lines;
    int top;
    int idx;
    int char_offset;
    char* chars;
    char* line;

    reset_globals();
    g_msg_box_open = 0;
    g_msg_box_style = 0;
    g_msg_drawing_credits = 1;
    chars = (char*)G2S_GetBG0CharPtr();
    zero = 0;
    MI_CpuFill32(chars, zero, 0x8000);
    if (arg < 0)
        return;

    g_current_msg_id = (arg + MSG_CREDITS);
    idx = g_current_msg_id;
    g_current_msg_entry = (u8*)((char*)g_message_entries + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)g_message_entries + idx * 8))->text_offset;
    g_msg_line_tiles = MSG_MAP_COLUMNS;
    g_msg_open_anim_step = 0;
    g_msg_line_indent = 0;
    lines = ((TextEntry*)((char*)g_message_entries + idx * 8))->line_count;
    top = 12 - lines;
    char_offset = (u16)(top << 10);
    g_msg_credit_line_tile = (top << 5);
    while (g_msg_state != MSG_STATE_WAIT_CLOSE) {
        measure_line(0);
        g_msg_line_indent = (MSG_SCREEN_WIDTH - g_msg_line_width) >> 1;
        line = (char*)G2S_GetBG0CharPtr() + char_offset;
        line_zero = 0;
        MI_CpuFill32(line, line_zero, 0x800);
        DialogMessage::layout_line();
        draw_line(MSG_MAP_COLUMNS);
        char_offset = (u16)(char_offset + 0x800);
        g_msg_credit_line_tile = g_msg_credit_line_tile + MSG_MAP_COLUMNS * 2;
    }
}

void DialogMessage::reset_sub_bg0_screen_map(void)
{
    u16* scr = (u16*)G2S_GetBG0ScrPtr();
    int i = 0;
    do {
        scr[i] = i;
        i++;
    } while (i < 1024);
}

void DialogMessage::open_demo_message(void)
{
    volatile int li;
    volatile unsigned short ls;
    int idx;
    int p, s;
    u16* q;
    int i, cnt, rem, div;
    u8* bc_ptr;

    g_current_msg_id = 0;
    reset_globals();

    idx = g_current_msg_id;
    g_msg_box_win_left = MSG_BOX_OPEN_FROM_X;
    g_msg_box_win_top = MSG_BOX_OPEN_FROM_Y;
    g_msg_box_open = 0;
    g_msg_box_style = 1;
    g_current_msg_entry = (u8*)((char*)g_message_entries + idx * 8);
    g_msg_text_cursor = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size
            + ((TextEntry*)((char*)g_message_entries + idx * 8))->text_offset;

    g_msg_line_tiles = ((((((TextEntry*)g_current_msg_entry)->width / 8) * 9) + 7) / 8);
    g_msg_open_anim_step = 0;
    g_msg_line_indent = 0;

    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void*)p, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void*)s, ls, MSG_SCREEN_SIZE);

    q = (u16*)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1);
    div = g_msg_line_tiles;
    cnt = div * ((TextEntry*)g_current_msg_entry)->line_count * 2;
    for (i = 0; i < cnt; i++) {
        rem = i % div;
        q[rem] = (i + MSG_GLYPH_FIRST_TILE);
        if (div - 1 == rem) {
            q += MSG_MAP_COLUMNS;
        }
        cnt = div * ((TextEntry*)g_current_msg_entry)->line_count * 2;
    }

    bc_ptr = &g_msg_state;
    while (*bc_ptr < MSG_STATE_FIRST_WAITING) {
        DialogMessage::refresh_frame();
    }
    set_bg3_offset(-0x11, -0x3c);
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

void DialogMessage::open_message(int msgID)
{
    TextEntry* entry;
    u8 disp2;
    u8 t;
    u16* map;
    s32 tile;
    u8 divisor;
    s32 i;
    volatile u16 main_blank;
    volatile u16 sub_blank;
    volatile u16 bg3_blank;
    volatile s32 main_zero;
    volatile s32 sub_zero;
    volatile s32 bg3_zero;

    if (g_message_info_section->message_count <= (u16)msgID)
        return;

    g_current_msg_id = msgID;
    reset_globals();

    g_msg_box_open = 1;
    g_msg_box_win_left = MSG_BOX_OPEN_FROM_X;
    g_msg_box_win_top = MSG_BOX_OPEN_FROM_Y;
    if (g_current_msg_id >= MSG_FIRST_SIGN && g_current_msg_id < MSG_END_OF_SIGNS) {
        g_msg_box_style = 1;
        sound_play_bank2_2_d(NCS_SE_SYS_KANBAN_OPEN);
    } else {
        g_msg_box_style = 0;
        if (!is_game_mode(GAME_MODE_CASTLE_FALL))
            sound_play_bank2_2_d(NCS_SE_SYS_WIN_OPEN);
    }

    entry = &g_message_entries[g_current_msg_id];
    g_current_msg_entry = (u8*)entry;
    {
        s32 ev = entry->text_offset;
        s32 sum = g_message_bank_base + MSG_BANK_TEXT_OFFSET + g_message_info_section->section_size;
        g_msg_text_cursor = sum + ev;
    }
    g_msg_line_tiles = (MSG_PX_TO_TILES(entry->width));

    if (is_game_mode(0) && !(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)
        && !is_kuppa_script_running()) {
        g_msg_box_left = 0x10;
        g_msg_box_top = 0x64;
        g_msg_box_center_x = ((((g_msg_line_tiles + MSG_BOX_BORDER_TILES) / 2) * 8) + 0xf);
        g_msg_box_center_y = ((((entry->line_count * 2 + 1) * 8) / 2) + 0x63);
        g_msg_box_win_left = g_msg_box_center_x;
        g_msg_box_win_top = g_msg_box_center_y;
    } else if (is_game_mode(GAME_MODE_CASTLE_FALL)) {
        g_msg_box_left = (((MSG_MAP_COLUMNS - (g_msg_line_tiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
        g_msg_box_center_x = MSG_SCREEN_CENTER_X;
        g_msg_box_top = 0xa0;
        g_msg_box_center_y = ((((entry->line_count) * 16) / 2) + 0x9f);
        g_msg_box_win_left = MSG_SCREEN_CENTER_X;
        g_msg_box_win_top = g_msg_box_center_y;
    } else {
        g_msg_box_left = (((MSG_MAP_COLUMNS - (g_msg_line_tiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
        g_msg_box_center_x = MSG_SCREEN_CENTER_X;
        g_msg_box_center_y = 0x63;
        g_msg_box_top = (0x64 - (((entry->line_count * 2 + 2) * 8) / 2));
        g_msg_box_win_left = MSG_SCREEN_CENTER_X;
        g_msg_box_win_top = 0x63;
        if (should_lower_music() != 0)
            Audio::change_music_volume(MSG_TALK_MUSIC_VOLUME, MSG_MUSIC_DUCK_RATE);
    }

    g_msg_open_anim_step = 0;
    g_msg_line_indent = 0;
    if (g_loaded_font_kind == MSG_FONT_KIND_MAIN_BG1) {
        {
            void* pa = (char*)G2_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            main_zero = 0;
            MI_CpuFill32(pa, main_zero, 0x4000);
        }
        {
            void* pb = (u16*)G2_GetBG1ScrPtr() + 0x100;
            main_blank = 0x3ff;
            MI_CpuFill16(pb, main_blank, 0x400);
        }
        map = (u16*)G2_GetBG1ScrPtr() + 0x127;
        set_bg1_offset(0, 0);
        tile = MSG_GLYPH_FIRST_TILE;
        g_msg_box_open = 0;
    } else if (g_loaded_font_kind == MSG_FONT_KIND_SUB_BG1) {
        {
            void* pa = (char*)G2S_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            sub_zero = 0;
            MI_CpuFill32(pa, sub_zero, MSG_GLYPH_CHAR_SIZE);
        }
        {
            void* pb = G2S_GetBG1ScrPtr();
            sub_blank = 0x22ff;
            MI_CpuFill16(pb, sub_blank, MSG_SCREEN_SIZE);
        }
        map = (u16*)G2S_GetBG1ScrPtr() + MSG_MAP_POS(1, 1);
        set_sub_bg1_offset(4 - g_msg_box_left, 4 - g_msg_box_top);
        tile = 0x2200;
    } else {
        {
            void* pa = (u8*)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            bg3_zero = 0;
            MI_CpuFill32(pa, bg3_zero, 0x3000);
        }
        {
            void* pb = G2_GetBG3ScrPtr();
            bg3_blank = 0x37f;
            MI_CpuFill16(pb, bg3_blank, MSG_SCREEN_SIZE);
        }
        map = (u16*)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1);
        if (is_game_mode(GAME_MODE_CASTLE_FALL))
            set_bg3_offset(-g_msg_box_left, 8 - g_msg_box_top);
        else
            set_bg3_offset(-g_msg_box_left, 4 - g_msg_box_top);
        tile = MSG_GLYPH_FIRST_TILE;
    }

    divisor = g_msg_line_tiles;
    for (i = 0; i < (divisor * ((TextEntry*)g_current_msg_entry)->line_count * 2); i++) {
        s32 rem = i % divisor;
        map[rem] = tile;
        if (divisor - 1 == rem)
            map += MSG_MAP_COLUMNS;
        tile++;
    }

    while ((t = g_msg_state) < MSG_STATE_FIRST_WAITING)
        DialogMessage::refresh_frame();
    g_msg_state_after_open = t;

    disp2 = g_loaded_font_kind;
    if (disp2 == MSG_FONT_KIND_MAIN_BG1) {
        g_main_screen_layers |= DISPLAY_LAYER_BG1;
        GX_SetVisiblePlane(g_main_screen_layers);
        return;
    }
    if (disp2 == MSG_FONT_KIND_SUB_BG1) {
        G2S_SetBlendBrightness(g_sub_screen_layers | GX_BLEND_PLANEMASK_BD, -7);
        G2S_SetWnd0InsidePlane(g_sub_screen_layers | GX_WND_PLANEMASK_BG1, 1);
        G2S_SetWndOutsidePlane(
                GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, 0
        );
        G2S_SetWnd0Position(
                g_msg_box_win_left,
                g_msg_box_win_top,
                g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
                g_msg_box_center_y * 2 - g_msg_box_win_top + 1
        );
        GXS_SetVisibleWnd(GX_WNDMASK_W0);
        g_sub_screen_layers |= DISPLAY_LAYER_BG1;
        GXS_SetVisiblePlane(g_sub_screen_layers);
        return;
    }

    if (g_current_msg_id >= MSG_FIRST_SIGN && g_current_msg_id < MSG_END_OF_SIGNS) {
        G2_SetBlendBrightness(
                g_main_screen_layers & ~(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD),
                7
        );
    } else {
        G2_SetBlendBrightness(
                g_main_screen_layers & ~(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD),
                -8
        );
    }
    G2_SetWnd0InsidePlane(g_main_screen_layers | GX_WND_PLANEMASK_BG3, 1);
    G2_SetWndOutsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0
    );
    G2_SetWnd0Position(
            g_msg_box_win_left,
            g_msg_box_win_top,
            g_msg_box_center_x * 2 - g_msg_box_win_left + 1,
            g_msg_box_center_y * 2 - g_msg_box_win_top + 1
    );
    g_msg_state = MSG_STATE_IDLE;
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(g_main_screen_layers);
}

int DialogMessage::should_lower_music(void)
{
    short v;
    unsigned int b;
    if (g_msg_dialogue_active != 0)
        goto no;
    b = (g_game_mode == GAME_MODE_CASTLE_FALL);
    if (b != 0)
        goto no;
    v = g_current_msg_id;
    if (v == 0xcc)
        goto no;
    if (v == 0xce)
        goto no;
    if (v == 0xd0)
        goto no;
    if (v == 0xd3)
        goto no;
    if (v == 0xd4)
        goto no;
    if (v == 0xd5)
        goto no;
    if (v == 0xd6)
        goto no;
    if (v == 0xdb)
        goto no;
    if (v == 0xdc)
        goto no;
    if (v == 0xdd)
        goto no;
    if (v == 0xde)
        goto no;
    if (v == 0xe3)
        goto no;
    if (v == 0xe4)
        goto no;
    if (v == 0xe5)
        goto no;
    if (v == 0xe6)
        goto no;
    return 1;
no:
    return 0;
}

struct Pair {
    unsigned short v;
    unsigned short pad;
};

extern "C" int object_message_id_to_actual_message_id(s16 id)
{
    int i;
    extern struct Pair s_object_message_ranges[];
    extern struct Pair s_object_message_range_targets[];
    for (i = 0x61; i > 0; i--) {
        if (s_object_message_ranges[i].v > id && s_object_message_ranges[i - 1].v <= id) {
            return (unsigned short)((id - s_object_message_ranges[i - 1].v)
                                    + s_object_message_range_targets[i - 1].v);
        }
    }
    return id;
}

void DialogMessage::open_object_message(s16 object_msg_id)
{
    s16 id = object_message_id_to_actual_message_id(object_msg_id);
    open_message(id);
}

void DialogMessage::reset_all_globals()
{
    reset_globals();
    g_msg_box_open = 0;
}

enum LoadFontAssetId {
    ASSET_D_2D_MARIO_3DFONT_NCL_BIN = 0x0237
};
enum LoadFontArchivedFile {
    ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN = 0x980d,
    ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN = 0x980e,
};

extern "C" void load_font(unsigned char arg)
{
    void* file;
    void* chars;
    g_loaded_font_kind = arg;
    chars = load_file(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN);
    if (g_loaded_font_kind == 2) {
        load_file_at(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN, mg_get_work_buffer());
        g_msg_font_work_buffer = mg_get_work_buffer();
        file = load_file(ASSET_D_2D_MARIO_3DFONT_NCL_BIN);
        GX_LoadBGPltt((u16*)file + 1, 2, 0x20);
        deallocate(file);
    } else if (g_loaded_font_kind == 1) {
        MI_CpuCopy32(chars, G2S_GetBG1CharPtr(), 0x4000);
        file = load_file(ASSET_D_2D_MARIO_3DFONT_NCL_BIN);
        GXS_LoadBGPltt(file, 0x40, 0x20);
        deallocate(file);
    } else {
        MI_CpuCopy32(chars, G2_GetBG3CharPtr(), 0x4000);
        file = load_file(ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN);
        decompress_lz16(file, (u8*)G2_GetBG3CharPtr() + 0x8000);
        deallocate(file);
    }
    deallocate(chars);
    g_msg_box_open = 0;
    g_current_msg_id = -1;
}

void DialogMessage::load_text()
{
    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        g_message_bank_base = (int)load_file(MESSAGE_BANK_SPN_ASSET);
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        g_message_bank_base = (int)load_file(MESSAGE_BANK_ITL_ASSET);
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        g_message_bank_base = (int)load_file(MESSAGE_BANK_GMN_ASSET);
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        g_message_bank_base = (int)load_file(MESSAGE_BANK_FRN_ASSET);
    } else {
        g_message_bank_base = (int)load_file(MESSAGE_BANK_ENG_ASSET);
    }
    set_text_globals();
}
