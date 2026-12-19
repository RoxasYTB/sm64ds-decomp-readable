#ifndef DSMT_MESSAGE_WINDOW_H
#define DSMT_MESSAGE_WINDOW_H

#include "base_types.h"
#include "menu/core/settings_screen.h"

typedef struct Ov007MessageWindow {
    s32 kind;
    s32 state;
    s32 timer;
    s32 scale;
    s32 text_drawn;
    s32 pad_14;
    s32 text_line;
} Ov007MessageWindow;

typedef char Ov007MessageWindowSizeMustBe0x1c[sizeof(Ov007MessageWindow) == 0x1c ? 1 : -1];

typedef struct Ov007MessageRange {
    u16 first_id;
    u16 first_index;
} Ov007MessageRange;

#ifdef __cplusplus
extern "C" {
#endif

extern Ov007MessageWindow g_message_window;
extern char g_message_bank_name[48];
extern const s16 g_message_window_show_frames[14];
extern const s32 g_menu_text_plane_sizes[3];
extern const s32 g_sound_mode_message_ids[3];
extern const u16 g_menu_font_palette[6];
extern const u16 g_message_window_message_ids[14];
extern const u32 g_glyph_keep_masks[9];
extern const u32 g_text_color_masks[16];
extern const u8 g_digit_glyphs[12];
extern const u8 g_message_window_first_lines[80];
extern const u8 g_slot_heading_glyphs[4];
extern s32 g_menu_text_color;
extern u8 g_glyph_widths[256];
extern Ov007MessageRange s_object_message_ranges[];
extern u16 g_glyph_sheet_first_tile;

int message_window_is_open(void);
int message_window_is_shown(void);
void* menu_text_get_main_screen(void);
void* menu_text_get_source_screen(void);
void* menu_text_get_sub_screen(void);
void menu_text_draw_record_board(int slot, MenuSettings* settings, int alt);
void menu_text_scroll_record_board(int n);
void message_window_close(void);
void message_window_open(int kind);

#ifdef __cplusplus
}
#endif

int menu_text_message_id_to_index(int id);
int message_window_get_kind(void);
void menu_text_clear_main_plane(void);
void menu_text_draw_glyph(int plane, int glyph);
void menu_text_draw_number(int plane, int value);
void menu_text_draw_slot_heading(int plane, int slot);
void menu_text_draw_string(int plane, u8* s, int mode);
void menu_text_init(
        void* unused, void* sheet, int base_tile, void* plane0, void* plane1, int plane2, void* bank
);
void menu_text_load_font_palette(void);
void menu_text_repeat_glyph(int plane, int glyph, int n);
void message_window_create(int camera, int texture, int language);
void message_window_destroy(void);
void message_window_draw(void);
void message_window_layout_frame(void);
void message_window_set_closed(void);
void message_window_start(int kind, int state);
void message_window_update(void);

#endif
