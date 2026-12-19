#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_work.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_bank.h"
#include "menu/core/menu_message_window.h"

#define MENU_GLYPH_SPACE      0x4d
#define MENU_GLYPH_UNKNOWN    0x47
#define MENU_UNKNOWN_DASHES   5
#define MENU_STRING_BREAK     0xfd
#define MENU_STRING_END       0xff
#define MENU_SPACE_WIDTH      4
#define MENU_PLANE_WIDTH      256
#define MENU_GLYPH_ROWS       16
#define MENU_TILE_PAIR_WORDS  0xf8
#define MENU_NUMBER_DIGIT_PX  7
#define MENU_SLOT_HEADING_MSG 0x1f63
#define MENU_MSG_RANGE_LAST   0x1f40
#define MENU_SCREEN_BYTES     0x600
#define MENU_TEXT_SCREEN_ROWS 24
#define MENU_TEXT_PALETTE     0xf
#define MENU_FONT_PLTT_OFFSET 0x1f6
#define MENU_FONT_PLTT_SIZE   10
#define MENU_STRING_MAX       0x100
#define MENU_NUMBER_DIGITS    3
#define MENU_TILE_ROWS        8
#define MENU_TILE_WORDS       8
#define MENU_PLANE_ROWS       0x17
#define MENU_PLANE_ROW_WORDS  0x100
#define MENU_PLANE_ROW_BYTES  0x400
#define MENU_BOARD_ROWS       0x24
#define MENU_PLANE_BOARD      2
#define MENU_GLYPH_ONE        1
#define MENU_ONE_KERN         2

#define MENU_TEXT_COLOR_SELECTED   0xb
#define MENU_TEXT_COLOR_UNSELECTED 0xc
#define MENU_TEXT_COLOR_ICON       0xd
#define MENU_TEXT_COLOR_DEFAULT    0xe
#define MENU_TEXT_COLOR_WINDOW     0xf

#define MENU_GLYPH_COIN  0xee
#define MENU_GLYPH_TIMES 0xef
#define MENU_GLYPH_STAR  0xf0

#define MENU_STRING_CENTER 0
#define MENU_STRING_LEFT   1
#define MENU_STRING_RIGHT  2

#define BOARD_LINES            18
#define BOARD_LINE_HEADING     0
#define BOARD_LINE_SUBHEADS    1
#define BOARD_LINE_LEVEL_1D    0x11
#define BOARD_FIRST_COURSE_LINE 2
#define BOARD_COURSES_PER_SLOT 0xf
#define BOARD_COL_HEADING      0x5d
#define BOARD_COL_SUBHEAD_LEFT 0x30
#define BOARD_COL_RIGHT        0xc0
#define BOARD_COL_LEVEL_1D     0xc
#define BOARD_COL_COURSE       6
#define BOARD_COL_STARS        0x9c
#define BOARD_MAX_STARS_SHOWN  7
#define BOARD_OFFSET_STARS      0x11
#define BOARD_OFFSET_COINS      0x3e
#define BOARD_OFFSET_FIRST_STAR 0x6b
#define BOARD_MSG_SUBHEAD_LEFT      0x1f57
#define BOARD_MSG_SUBHEAD_RIGHT     0x1f58
#define BOARD_MSG_SUBHEAD_RIGHT_ALT 0x1f62
#define BOARD_MSG_LEVEL_1D          0x13b0
#define BOARD_MSG_FIRST_COURSE      0x1388
#define MENU_MSG_BACKLIGHT_ON       0x1f51
#define MENU_MSG_BACKLIGHT_OFF      0x1f52

#define HEADER_SOUND_COL     0xac
#define HEADER_SOUND_LINE    4
#define HEADER_BACKLIGHT_ON_COL  0x8c
#define HEADER_BACKLIGHT_OFF_COL 0xcc
#define HEADER_BACKLIGHT_LINE    0xa

#define MSGWIN_NOTICE_WIDTH   192
#define MSGWIN_NOTICE_HEIGHT  88
#define MSGWIN_PROGRESS_HEIGHT 64
#define MSGWIN_CHOICE_WIDTH   200
#define MSGWIN_CHOICE_HEIGHT  104
#define MSGWIN_TEXT_SCALE     0xaf0
#define MSGWIN_HOLD_FRAMES    60
#define FRAME_TILE_NONE          0xffff
#define FRAME_TILE_TOP_LEFT      0
#define FRAME_TILE_TOP           1
#define FRAME_TILE_TOP_RIGHT     2
#define FRAME_TILE_LEFT          4
#define FRAME_TILE_RIGHT         6
#define FRAME_TILE_BOTTOM_LEFT   8
#define FRAME_TILE_BOTTOM        9
#define FRAME_TILE_BOTTOM_RIGHT  0xa
#define FRAME_DEPTH              0xffffec04
#define FILL_ALPHA               0x18000
#define FILL_POLYGON_ID          0x1d
#define FRAME_POLYGON_ID         0x1e
#define FILL_POLYGON_ATTR        0x800
#define FRAME_BORDER_PX          2

enum Ov007MessageWindowState {
    OV007_WINDOW_OPENING = 0,
    OV007_WINDOW_HOLDING = 1,
    OV007_WINDOW_SHOWN = 2,
    OV007_WINDOW_CLOSING = 3,
    OV007_WINDOW_CLOSED = 4
};

u32* g_glyph_sheet;
MenuSprite* g_message_window_frame;
s32 g_menu_text_column;
s32 g_menu_text_line;
MenuSprite* g_message_window_fill;
struct MenuCamera* g_message_window_camera;
s32 g_menu_text_language;
u32* g_menu_text_planes[3];
u16 g_message_window_frame_tiles[650];
u16 g_menu_text_source_screen[768];
u16 g_menu_text_sub_screen[768];
u16 g_menu_text_main_screen[768];

static inline int glyph_width(int glyph)
{
    return glyph == MENU_GLYPH_SPACE ? MENU_SPACE_WIDTH : g_glyph_widths[glyph];
}

int menu_text_message_id_to_index(int id)
{
    int i = 0;
    for (;;) {
        int first = s_object_message_ranges[i].first_id;
        int next = s_object_message_ranges[i + 1].first_id;
        if (first <= id && id < next) {
            return s_object_message_ranges[i].first_index + (id - first);
        }
        if (next >= MENU_MSG_RANGE_LAST) {
            return s_object_message_ranges[i + 1].first_index + (id - next);
        }
        i++;
    }
}

void menu_text_draw_glyph(int plane, int glyph)
{
    int w;
    u32 pal;
    int adj;
    int pos;
    int row, col;
    u16 tile;
    u16 t;
    int i;
    u32* dst;
    u32 palmask;
    u32* src;
    int q, rem;
    int shift;

    pal = g_menu_text_color;
    if (glyph == MENU_GLYPH_STAR || glyph == MENU_GLYPH_COIN)
        pal = MENU_TEXT_COLOR_ICON;

    if (glyph == MENU_GLYPH_SPACE) {
        g_menu_text_column += MENU_SPACE_WIDTH;
        return;
    }

    w = glyph_width(glyph);

    adj = 0;
    if (glyph == MENU_GLYPH_ONE)
        adj += MENU_ONE_KERN;
    w -= adj;
    pos = g_menu_text_column + adj;
    g_menu_text_column = pos;
    if (pos >= MENU_PLANE_WIDTH - w)
        return;

    row = glyph >> 5;
    col = glyph - (row << 5);
    tile = (col + (row << 6));
    t = (g_glyph_sheet_first_tile + tile);

    q = pos >> 3;
    rem = pos - (q << 3);

    dst = g_menu_text_planes[plane] + (q + g_menu_text_line * 32) * 8;
    src = g_glyph_sheet + t * 8;

    shift = rem * 4;
    palmask = g_text_color_masks[pal];

    for (i = 0; i < MENU_GLYPH_ROWS; i++) {
        u32 s = *src++ & palmask;
        *dst = (*dst & g_glyph_keep_masks[rem]) | (s << shift);
        if (rem != 0) {
            u32* d2 = (dst + MENU_TILE_WORDS);
            *d2 = (*d2 & ~g_glyph_keep_masks[rem]) | (s >> (32 - shift));
        }
        dst++;
        if (i == MENU_TILE_ROWS - 1) {
            dst += MENU_TILE_PAIR_WORDS;
            src += MENU_TILE_PAIR_WORDS;
        }
    }

    g_menu_text_column += w;
}

void menu_text_repeat_glyph(int plane, int glyph, int n)
{
    int i = 0;
    if (n <= 0)
        return;
    do {
        menu_text_draw_glyph(plane, glyph);
        i++;
    } while (i < n);
}

void menu_text_draw_string(int plane, u8* s, int mode)
{
    u8 buf[MENU_STRING_MAX];
    s32 newline;
    int x0;
    int n;
    s32 width;
    int i;
    int c;
    s32 cont;
    s32 flush;

    newline = 1;
    cont = 1;
    flush = 0;
    x0 = g_menu_text_column;

    do {
        c = *s;
        if (newline) {
            width = 0;
            n = 0;
            newline = 0;
        }
        switch (c) {
            case MENU_STRING_BREAK:
                newline = 1;
                flush = 1;
                break;
            case MENU_STRING_END:
                cont = 0;
                flush = 1;
                break;
            default:
                buf[n] = c;
                n++;
                width += glyph_width(c);
                break;
        }
        if (flush) {
            switch (mode) {
                case MENU_STRING_LEFT:
                    g_menu_text_column = x0;
                    break;
                case MENU_STRING_CENTER:
                    g_menu_text_column = x0 - width / 2;
                    break;
                case MENU_STRING_RIGHT:
                    g_menu_text_column = x0 - width;
                    break;
            }
            for (i = 0; i < n; i++)
                menu_text_draw_glyph(plane, buf[i]);
            flush = 0;
        }
        if (newline) {
            g_menu_text_column = x0;
            g_menu_text_line += 2;
        }
        s++;
    } while (cont);
}

void menu_text_draw_number(int plane, int value)
{
    char buf[3];
    int i;
    int saved;
    int count;
    char* p;
    saved = g_menu_text_column;
    count = math_split_digits(value, MENU_NUMBER_DIGITS, buf, 10);
    p = buf + MENU_NUMBER_DIGITS - 1;
    for (i = MENU_NUMBER_DIGITS - 1; i >= 0; i--) {
        if (*p >= 0)
            menu_text_draw_glyph(plane, g_digit_glyphs[*p]);
        p--;
    }
    g_menu_text_column = saved + count * MENU_NUMBER_DIGIT_PX;
}

void menu_text_draw_slot_heading(int plane, int slot)
{
    int msg;

    if (slot >= 0) {
        msg = menu_text_message_id_to_index(MENU_SLOT_HEADING_MSG);
        msg = message_bank_get_text(0, msg);
        menu_text_draw_string(plane, (u8*)msg, 1);

        g_menu_text_column = g_menu_text_column + MENU_SPACE_WIDTH;
        menu_text_draw_glyph(plane, g_slot_heading_glyphs[slot]);
    } else {
        menu_text_repeat_glyph(plane, MENU_GLYPH_UNKNOWN, MENU_UNKNOWN_DASHES);
    }
}

void message_window_layout_frame(void)
{
    volatile u16 v0;
    volatile u16 v1;
    volatile u16 v2;
    int w;
    int h;
    int botrow;
    int i;
    int row;

    {
        MenuSprite* frame = g_message_window_frame;
        w = frame->width >> 3;
        h = frame->height >> 3;
    }

    v0 = FRAME_TILE_NONE;
    MI_CpuFill16(g_message_window_frame_tiles, v0, (w * h) << 1);
    v1 = 1;
    MI_CpuFill16(g_message_window_frame_tiles, v1, w << 1);
    v2 = FRAME_TILE_BOTTOM;
    botrow = (h - 1) * w;
    MI_CpuFill16(g_message_window_frame_tiles + botrow, v2, w << 1);

    i = 0;
    if (h > 0) {
        row = 0;
        do {
            g_message_window_frame_tiles[row] = FRAME_TILE_LEFT;
            g_message_window_frame_tiles[(int)(((long long)row)) + w - 1] = FRAME_TILE_RIGHT;
            i++;
            row += w;
        } while (i < h);
    }

    g_message_window_frame_tiles[0] = 0;
    g_message_window_frame_tiles[w - 1] = FRAME_TILE_TOP_RIGHT;
    g_message_window_frame_tiles[botrow] = FRAME_TILE_BOTTOM_LEFT;
    g_message_window_frame_tiles[(unsigned int)w * h - 1] = FRAME_TILE_BOTTOM_RIGHT;

    g_message_window_fill->screen_x = g_message_window_frame->screen_x;
    g_message_window_fill->screen_y = g_message_window_frame->screen_y;
    g_message_window_fill->width = (g_message_window_frame->width - FRAME_BORDER_PX);
    g_message_window_fill->height = (g_message_window_frame->height - FRAME_BORDER_PX);

    g_message_window_fill->size_for_camera(g_message_window_camera);
    g_message_window_fill->place_in_world(g_message_window_camera);
    g_message_window_frame->size_for_camera(g_message_window_camera);
    g_message_window_frame->place_in_world(g_message_window_camera);
}

void message_window_start(int kind, int state)
{
    volatile int z = 0;
    g_message_window.state = state;
    g_message_window.kind = kind;
    g_message_window.timer = 0;
    g_message_window.scale = 0;
    g_message_window.text_drawn = 0;
    MI_CpuFillFast(g_menu_text_planes[0], z, g_menu_text_plane_sizes[0]);
    input_lock_set(0);
}

void message_window_set_closed(void)
{
    g_message_window.kind = 0;
    g_message_window.state = OV007_WINDOW_CLOSED;
    input_lock_clear(0);
}

void message_window_create(int camera, int texture, int language)
{
    if (g_message_window_fill == 0 && g_message_window_frame == 0) {
        g_message_window_fill = sprite_create(1);
        g_message_window_fill->depth = FRAME_DEPTH;
        g_message_window_fill->alpha = FILL_ALPHA;
        g_message_window_fill->draw_flags |= SPRITE_DRAW_PLAIN;
        g_message_window_fill->polygon_id = FILL_POLYGON_ID;
        g_message_window_fill->polygon_attr = FILL_POLYGON_ATTR;
        g_message_window_frame = sprite_create(1);
        g_message_window_frame->depth = FRAME_DEPTH;
        g_message_window_frame->polygon_id = FRAME_POLYGON_ID;
        g_message_window_frame->tex_color0 = 1;
        g_message_window_frame->draw_flags |= SPRITE_DRAW_TILEMAP;
        g_message_window_frame->tilemap = g_message_window_frame_tiles;
        *g_message_window_frame->frames = (void*)texture;
    }
    g_message_window_camera = (struct MenuCamera*)camera;
    g_message_window.kind = 0;
    g_message_window.state = OV007_WINDOW_CLOSED;
    g_message_window.timer = 0;
    g_message_window.scale = 0;
    g_message_window.text_drawn = 0;
    g_menu_text_language = language;
}

void message_window_destroy(void)
{
    u32** sheet = &g_glyph_sheet;
    u16* base_tile = &g_glyph_sheet_first_tile;
    if (sheet != 0 && base_tile != 0) {
        *sheet = 0;
        *base_tile = 0;
    }
    message_bank_unbind();
    if (g_message_window_fill != 0) {
        g_message_window_fill->destroy();
        g_message_window_fill = 0;
    }
    if (g_message_window_frame != 0) {
        g_message_window_frame->destroy();
        g_message_window_frame = 0;
    }
}

void menu_text_init(
        void* unused, void* sheet, int base_tile, void* plane0, void* plane1, int plane2, void* bank
)
{
    message_bank_bind(0, (struct MessageBank*)bank, g_message_bank_name);

    g_glyph_sheet_first_tile = base_tile;
    g_glyph_sheet = (u32*)sheet;
    g_menu_text_column = 0;
    g_menu_text_line = 0;

    g_menu_text_color = MENU_TEXT_COLOR_DEFAULT;

    g_menu_text_planes[0] = (u32*)plane0;
    g_menu_text_planes[1] = (u32*)plane1;
    g_menu_text_planes[2] = (u32*)plane2;

    {
        volatile int v1 = 0;
        MI_CpuFillFast(g_menu_text_planes[0], v1, g_menu_text_plane_sizes[0]);
    }
    {
        volatile int v2 = 0;
        MI_CpuFillFast(g_menu_text_planes[1], v2, g_menu_text_plane_sizes[1]);
    }

    if (plane2 != 0) {
        volatile int v3 = 0;
        MI_CpuFillFast(g_menu_text_planes[2], v3, g_menu_text_plane_sizes[2]);
    }

    bg_screen_fill_tile_sequence(g_menu_text_source_screen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    MI_CpuCopyFast(g_menu_text_source_screen, g_menu_text_main_screen, MENU_SCREEN_BYTES);
    MI_CpuCopyFast(g_menu_text_source_screen, g_menu_text_sub_screen, MENU_SCREEN_BYTES);

    message_window_start(0, OV007_WINDOW_CLOSED);
    menu_text_clear_main_plane();
}

void menu_text_load_font_palette(void)
{
    GX_LoadBGPltt(g_menu_font_palette, MENU_FONT_PLTT_OFFSET, MENU_FONT_PLTT_SIZE);
    GXS_LoadBGPltt(g_menu_font_palette, MENU_FONT_PLTT_OFFSET, MENU_FONT_PLTT_SIZE);
}

void* menu_text_get_main_screen(void)
{
    return g_menu_text_main_screen;
}

void* menu_text_get_sub_screen(void)
{
    return g_menu_text_sub_screen;
}

void* menu_text_get_source_screen(void)
{
    return g_menu_text_source_screen;
}

void menu_text_draw_record_board(int slot, MenuSettings* settings, int alt)
{
    volatile int zero;
    int board_line;
    int b8, bc, b10;
    int cursor_line;
    int base15;

    zero = 0;
    MI_CpuFillFast(g_menu_text_planes[2], zero, g_menu_text_plane_sizes[2]);
    base15 = slot * BOARD_COURSES_PER_SLOT;
    g_menu_text_color = MENU_TEXT_COLOR_DEFAULT;

    board_line = 0;
    cursor_line = 0;
    for (; board_line < BOARD_LINES; board_line++) {
        g_menu_text_line = cursor_line;
        switch (board_line) {
            case BOARD_LINE_HEADING:
                g_menu_text_column = BOARD_COL_HEADING;
                menu_text_draw_slot_heading(MENU_PLANE_BOARD, slot);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_SPACE);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_SPACE);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
                menu_text_draw_number(MENU_PLANE_BOARD, settings->star_counts[slot]);
                break;
            case BOARD_LINE_SUBHEADS:
                g_menu_text_column = BOARD_COL_SUBHEAD_LEFT;
                menu_text_draw_string(
                        MENU_PLANE_BOARD,
                        (u8*)message_bank_get_text(0, menu_text_message_id_to_index(BOARD_MSG_SUBHEAD_LEFT)),
                        1
                );
                if (alt != 0) {
                    g_menu_text_column = BOARD_COL_RIGHT;
                    menu_text_draw_string(
                            MENU_PLANE_BOARD,
                            (u8*)message_bank_get_text(
                                    0, menu_text_message_id_to_index(BOARD_MSG_SUBHEAD_RIGHT_ALT)
                            ),
                            MENU_STRING_LEFT
                    );
                } else {
                    g_menu_text_column = BOARD_COL_RIGHT;
                    menu_text_draw_string(
                            MENU_PLANE_BOARD,
                            (u8*)message_bank_get_text(
                                    0, menu_text_message_id_to_index(BOARD_MSG_SUBHEAD_RIGHT)
                            ),
                            1
                    );
                }
                break;
            case BOARD_LINE_LEVEL_1D:
                g_menu_text_column = BOARD_COL_LEVEL_1D;
                menu_text_draw_string(
                        MENU_PLANE_BOARD,
                        (u8*)message_bank_get_text(0, menu_text_message_id_to_index(BOARD_MSG_LEVEL_1D)),
                        1
                );
                g_menu_text_column = BOARD_COL_STARS;
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
                menu_text_draw_number(MENU_PLANE_BOARD, settings->boot_args->level1_d_stars[slot]);
                break;
            default: {
                int row = menu_text_message_id_to_index(BOARD_MSG_FIRST_COURSE);
                row += board_line - BOARD_FIRST_COURSE_LINE;
                u8* m = (u8*)(base15 + (int)settings->boot_args);
                m += board_line - BOARD_FIRST_COURSE_LINE;
                b8 = m[BOARD_OFFSET_STARS];
                bc = m[BOARD_OFFSET_COINS];
                b10 = m[BOARD_OFFSET_FIRST_STAR];
                g_menu_text_column = BOARD_COL_COURSE;
                menu_text_draw_string(MENU_PLANE_BOARD, (u8*)message_bank_get_text(0, row), 1);
                g_menu_text_column = BOARD_COL_STARS;
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
                b8 = (b8 >= BOARD_MAX_STARS_SHOWN + 1) ? BOARD_MAX_STARS_SHOWN : b8;
                menu_text_draw_number(MENU_PLANE_BOARD, b8);
                g_menu_text_column = BOARD_COL_RIGHT;
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_COIN);
                menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
                menu_text_draw_number(MENU_PLANE_BOARD, bc);
                if (b10 != 0)
                    menu_text_draw_glyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
                break;
            }
        }
        cursor_line += 2;
    }
}

void menu_text_scroll_record_board(int n)
{
    volatile int z1, z2, z3, z4;
    if (n < MENU_PLANE_ROWS) {
        int b, a;
        a = MENU_PLANE_ROWS - n;
        b = MENU_BOARD_ROWS - a;
        if (b >= MENU_PLANE_ROWS)
            b = MENU_PLANE_ROWS - 1;
        MI_CpuCopyFast(
                g_menu_text_planes[2],
                g_menu_text_planes[1] + n * MENU_PLANE_ROW_WORDS,
                a * MENU_PLANE_ROW_BYTES
        );
        z1 = 0;
        MI_CpuFillFast(g_menu_text_planes[1], z1, n * MENU_PLANE_ROW_BYTES);
        MI_CpuCopyFast(
                g_menu_text_planes[2] + a * MENU_PLANE_ROW_WORDS,
                g_menu_text_planes[0] + MENU_PLANE_ROW_WORDS,
                b * MENU_PLANE_ROW_BYTES
        );
        z2 = 0;
        MI_CpuFillFast(
                g_menu_text_planes[0] + (b + 1) * MENU_PLANE_ROW_WORDS,
                z2,
                (MENU_PLANE_ROWS - b) * MENU_PLANE_ROW_BYTES
        );
    } else {
        int a = n - (MENU_PLANE_ROWS - 1);
        z4 = 0;
        MI_CpuFillFast(g_menu_text_planes[1], z4, g_menu_text_plane_sizes[1]);
        z3 = 0;
        MI_CpuFillFast(g_menu_text_planes[0], z3, a * MENU_PLANE_ROW_BYTES);
        MI_CpuCopyFast(
                g_menu_text_planes[2],
                g_menu_text_planes[0] + a * MENU_PLANE_ROW_WORDS,
                (MENU_PLANE_ROWS - a) * MENU_PLANE_ROW_BYTES
        );
    }
}

void MenuBootArgs::draw_sound_and_backlight_text()
{
    int r;
    bg_screen_fill_tile_sequence(g_menu_text_source_screen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    bg_screen_fill_tile_sequence(g_menu_text_main_screen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    {
        volatile int z = 0;
        MI_CpuFillFast(g_menu_text_planes[0], z, g_menu_text_plane_sizes[0]);
    }
    g_menu_text_color = MENU_TEXT_COLOR_SELECTED;
    g_menu_text_column = HEADER_SOUND_COL;
    g_menu_text_line = HEADER_SOUND_LINE;
    r = menu_text_message_id_to_index(g_sound_mode_message_ids[this->sound_mode_item]);
    r = message_bank_get_text(0, r);
    menu_text_draw_string(0, (u8*)r, 0);
    g_menu_text_column = HEADER_BACKLIGHT_ON_COL;
    g_menu_text_line = HEADER_BACKLIGHT_LINE;
    if (this->backlight_on != 0) {
        g_menu_text_color = MENU_TEXT_COLOR_SELECTED;
    } else {
        g_menu_text_color = MENU_TEXT_COLOR_UNSELECTED;
    }
    r = menu_text_message_id_to_index(MENU_MSG_BACKLIGHT_ON);
    r = message_bank_get_text(0, r);
    menu_text_draw_string(0, (u8*)r, 0);
    g_menu_text_column = HEADER_BACKLIGHT_OFF_COL;
    g_menu_text_line = HEADER_BACKLIGHT_LINE;
    r = g_menu_text_color;
    if (r == MENU_TEXT_COLOR_SELECTED) {
        g_menu_text_color = MENU_TEXT_COLOR_UNSELECTED;
    } else {
        g_menu_text_color = MENU_TEXT_COLOR_SELECTED;
    }
    r = menu_text_message_id_to_index(MENU_MSG_BACKLIGHT_OFF);
    r = message_bank_get_text(0, r);
    menu_text_draw_string(0, (u8*)r, 0);
}

void message_window_open(int kind)
{
    switch (kind) {
        case MSGWIN_NONE:
            return;
        case MSGWIN_FILES_FAILED:
        case MSGWIN_MINIGAMES_FAILED:
        case MSGWIN_COPY_FAILED_FILE_A:
        case MSGWIN_COPY_FAILED_FILE_B:
        case MSGWIN_COPY_FAILED_FILE_C:
            g_message_window_frame->screen_x = FX32_CONST(128);
            g_message_window_frame->screen_y = FX32_CONST(98);
            g_message_window_frame->width = MSGWIN_NOTICE_WIDTH;
            g_message_window_frame->height = MSGWIN_NOTICE_HEIGHT;
            break;
        case MSGWIN_EMPTY_FILE:
        case MSGWIN_COPYING:
        case MSGWIN_COPY_DONE:
        case MSGWIN_ERASING:
        case MSGWIN_ERASE_DONE:
            g_message_window_frame->screen_x = FX32_CONST(128);
            g_message_window_frame->screen_y = FX32_CONST(90);
            g_message_window_frame->width = MSGWIN_NOTICE_WIDTH;
            g_message_window_frame->height = MSGWIN_PROGRESS_HEIGHT;
            g_message_window.text_line = HEADER_BACKLIGHT_LINE;
            break;
        case MSGWIN_COPY_CONFIRM:
        case MSGWIN_ERASE_CONFIRM:
            g_message_window_frame->screen_x = FX32_CONST(128);
            g_message_window_frame->screen_y = FX32_CONST(110);
            g_message_window_frame->width = MSGWIN_CHOICE_WIDTH;
            g_message_window_frame->height = MSGWIN_CHOICE_HEIGHT;
            g_message_window.text_line = HEADER_BACKLIGHT_LINE;
            break;
    }
    g_message_window.text_line = ((const u8(*)[6])g_message_window_first_lines)[kind][g_menu_text_language];
    message_window_start(kind, OV007_WINDOW_OPENING);
    message_window_layout_frame();
}

static inline int mul_fx(int a, int b)
{
    return (((s64)a * b) >> 12);
}

void message_window_update(void)
{
    switch (g_message_window.state) {
        case OV007_WINDOW_OPENING:
            if (g_message_window.text_drawn == 0) {
                if (g_message_window.scale == 0) {
                    volatile int zero;
                    zero = 0;
                    MI_CpuFillFast(g_menu_text_planes[0], zero, g_menu_text_plane_sizes[0]);
                } else if (g_message_window.scale >= MSGWIN_TEXT_SCALE) {
                    g_menu_text_color = MENU_TEXT_COLOR_WINDOW;
                    g_menu_text_column = MENU_PLANE_WIDTH / 2;
                    g_menu_text_line = g_message_window.text_line;
                    menu_text_draw_string(
                            0,
                            (u8*)message_bank_get_text(
                                    0,
                                    menu_text_message_id_to_index(
                                            g_message_window_message_ids[g_message_window.kind]
                                    )
                            ),
                            0
                    );
                    g_message_window.text_drawn = 1;
                    if (g_message_window.kind == MSGWIN_COPY_DONE) {
                        menu_sound_play(MENU_SOUND_COPY_COMP);
                    } else if (g_message_window.kind == MSGWIN_ERASE_DONE) {
                        menu_sound_play(MENU_SOUND_DEL_COMP);
                    }
                }
            }
            g_message_window.scale += FX32_CONST(0.0625);
            if (g_message_window.scale > FX32_CONST(1.0)) {
                g_message_window.scale = FX32_CONST(1.0);
                if (g_message_window.kind == MSGWIN_FILES_FAILED
                    || g_message_window.kind == MSGWIN_MINIGAMES_FAILED
                    || g_message_window.kind == MSGWIN_COPY_FAILED_FILE_A
                    || g_message_window.kind == MSGWIN_COPY_FAILED_FILE_B
                    || g_message_window.kind == MSGWIN_COPY_FAILED_FILE_C) {
                    g_message_window.state = OV007_WINDOW_HOLDING;
                } else {
                    g_message_window.state = OV007_WINDOW_SHOWN;
                }
            }
            break;
        case OV007_WINDOW_HOLDING:
            g_message_window.timer += 1;
            if (g_message_window.timer >= MSGWIN_HOLD_FRAMES) {
                g_message_window.timer = 0;
                g_message_window.state = OV007_WINDOW_SHOWN;
            }
            break;
        case OV007_WINDOW_SHOWN:
            if (g_message_window.timer == 0
                && (g_message_window.kind == MSGWIN_COPY_CONFIRM
                    || g_message_window.kind == MSGWIN_ERASE_CONFIRM)) {
                input_lock_clear(0);
            }
            {
                short shown_frames = g_message_window_show_frames[g_message_window.kind];
                if (shown_frames > 0) {
                    g_message_window.timer += 1;
                    if (g_message_window.timer >= shown_frames) {
                        message_window_close();
                    }
                }
            }
            break;
        case OV007_WINDOW_CLOSING:
            if (g_message_window.kind == MSGWIN_COPY_CONFIRM
                || g_message_window.kind == MSGWIN_ERASE_CONFIRM) {
                input_lock_set(0);
            }
            if (g_message_window.text_drawn != 0 && g_message_window.scale <= MSGWIN_TEXT_SCALE) {
                volatile int zero;
                zero = 0;
                g_message_window.text_drawn = 0;
                MI_CpuFillFast(g_menu_text_planes[0], zero, g_menu_text_plane_sizes[0]);
            }
            g_message_window.scale -= FX32_CONST(0.0625);
            if (g_message_window.scale < 0) {
                g_message_window.scale = 0;
                message_window_set_closed();
            }
            break;
        case OV007_WINDOW_CLOSED:
        default:
            break;
    }

    if (g_message_window.scale > 0) {
        int t = g_message_window.scale;
        int ease = mul_fx(t, FX32_CONST(2.0) - t);
        g_message_window_fill->scale_x = g_message_window_fill->scale_y = ease;
        g_message_window_frame->scale_x = g_message_window_frame->scale_y = ease;
    } else {
        g_message_window_fill->scale_x = g_message_window_fill->scale_y = 0;
        g_message_window_frame->scale_x = g_message_window_frame->scale_y = 0;
    }
}

void message_window_close(void)
{
    int kind = g_message_window.kind;
    g_message_window.state = OV007_WINDOW_CLOSING;
    g_message_window.timer = g_message_window_show_frames[kind];
    g_message_window.scale = FX32_CONST(1.0);
}

int message_window_get_kind(void)
{
    return g_message_window.kind;
}

void message_window_draw(void)
{
    g_message_window_fill->draw_self();
    g_message_window_frame->draw_self();
}

int message_window_is_open(void)
{
    return g_message_window.state != OV007_WINDOW_CLOSED;
}

int message_window_is_shown(void)
{
    return g_message_window.state == OV007_WINDOW_SHOWN;
}

void menu_text_clear_main_plane(void)
{
    volatile int x = 0;
    MI_CpuFillFast(g_menu_text_planes[0], x, g_menu_text_plane_sizes[0]);
    g_message_window.pad_14 = 0;
}

extern const u8 g_slot_heading_glyphs[4] = {
    10,
    11,
    12,
    0,
};
extern const u8 g_digit_glyphs[12] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0,
};
extern const u16 g_menu_font_palette[6] = {
    0x111, 0x68, 0x57ff, 0x7fff, 0x0, 0x0,
};
extern const s32 g_sound_mode_message_ids[3] = {
    8016,
    8014,
    8015,
};
extern const s32 g_menu_text_plane_sizes[3] = {
    0x6000,
    0x6000,
    0x9000,
};
extern const u16 g_message_window_message_ids[14] = {
    0, 8040, 8041, 8042, 8044, 8045, 8072, 8073, 8074, 8043, 8047, 8048, 8046, 0,
};
extern const s16 g_message_window_show_frames[14] = {
    0, -1, -1, 70, 60, 70, -1, -1, -1, -1, 60, 70, -1, 0,
};
extern const u32 g_glyph_keep_masks[9] = {
    0x0, 0xf, 0xff, 0xfff, 0xffff, 0xfffff, 0xffffff, 0xfffffff, 0xffffffff,
};
extern const u32 g_text_color_masks[16] = {
    0x0,        0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666, 0x77777777,
    0x88888888, 0x99999999, 0xaaaaaaaa, 0xbbbbbbbb, 0xcccccccc, 0xdddddddd, 0xeeeeeeee, 0xffffffff,
};
extern const u8 g_message_window_first_lines[80] = {
    0,  0,  0,  0,  0,  0,  10, 10, 10, 9,  10, 10, 10, 10, 9,  9,  10, 9,  10, 10,
    10, 10, 10, 9,  10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9,  10, 10,
    10, 10, 10, 10, 10, 9,  10, 10, 10, 10, 10, 10, 10, 10, 10, 9,  10, 10, 0,  0,
};
s32 g_menu_text_color = 14;
Ov007MessageWindow g_message_window = { 0x0, 0x4, 0x0, 0x0, 0x0, 0xffffffff, 0x0 };
u8 g_glyph_widths[256] = {
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 6, 5, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 5, 5, 7, 4, 8, 3, 6, 6, 3, 5, 5, 5, 5, 5, 6, 6, 5, 2, 5, 5, 4, 6, 5, 5, 5, 5, 5, 5,
    5, 5, 6, 6, 6, 6, 5, 6, 3, 3, 3, 3, 7, 6, 6, 0, 7, 0, 3, 6, 6, 9, 6, 6, 6, 9, 6, 5, 7, 0, 6, 0,
    0, 3, 3, 6, 6, 6, 6, 8, 6, 9, 5, 5, 8, 0, 5, 6, 0, 3, 6, 6, 0, 6, 2, 6, 4, 5, 5, 9, 8, 6, 7, 9,
    4, 6, 4, 4, 4, 5, 7, 3, 0, 3, 4, 9, 9, 9, 9, 7, 6, 6, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6, 4, 4, 6, 4,
    7, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 6, 5, 5, 8, 6, 5, 5, 5, 5, 4, 4, 4, 4,
    5, 6, 5, 5, 5, 6, 5, 6, 5, 5, 5, 5, 5, 6, 5, 6, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 7, 9, 9, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
char g_message_bank_name[48] = {
    0x6d, 0x65, 0x73, 0x73, 0x61, 0x67, 0x65, 0x20, 0x64, 0x61, 0x74, 0x61, 0x00, 0x00, 0x00, 0x00,
    0x4e, 0x43, 0x43, 0x4c, 0xff, 0xfe, 0x00, 0x01, 0x2c, 0x02, 0x00, 0x00, 0x10, 0x00, 0x02, 0x00,
    0x50, 0x41, 0x4c, 0x54, 0x10, 0x02, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
};
