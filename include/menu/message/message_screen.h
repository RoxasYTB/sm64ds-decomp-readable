#ifndef MESSAGE_H
#define MESSAGE_H
#include "base_types.h"

#define MSG_STATE_IDLE          0
#define MSG_STATE_LAYOUT        1
#define MSG_STATE_DRAW_LINE     2
#define MSG_STATE_SCROLL        3
#define MSG_STATE_CHOICE_ROW    4
#define MSG_STATE_CHOICE_COLUMN 5
#define MSG_STATE_CHOICE_TOUCH_DRAG      6
#define MSG_STATE_WAIT_PAGE     7
#define MSG_STATE_WAIT_CLOSE    8
#define MSG_STATE_CLOSED        9
#define MSG_STATE_FIRST_WAITING MSG_STATE_CHOICE_ROW

#define MSG_FONT_KIND_MAIN_BG3 0
#define MSG_FONT_KIND_SUB_BG1  1
#define MSG_FONT_KIND_MAIN_BG1 2

#define MSG_NUMBER_STARS_LEFT           0
#define MSG_NUMBER_RABBITS_CAUGHT       1
#define MSG_NUMBER_GLOWING_RABBITS_LEFT 2
#define MSG_NUMBER_DIGITS               3

#define MSG_TEXT_CODE_NUMBER    1
#define MSG_TEXT_CODE_CHOICE    2
#define MSG_TEXT_CODE_CHAR_PAIR 3
#define MSG_NUMBER_PLAYER_NAME  1

#define MSG_NUM_GLYPH_CODES     256
#define MSG_CHAR_UNKNOWN        0x47
#define VS_LANGUAGE_ENGLISH     0
#define VS_LANGUAGE_FRENCH      1
#define VS_LANGUAGE_GERMAN      2
#define VS_LANGUAGE_ITALIAN     3
#define VS_LANGUAGE_SPANISH     4

#define MSG_CODE_LINE_END 0xfd
#define MSG_CODE_ESCAPE   0xfe
#define MSG_CODE_END      0xff

#define MSG_CHOICE_MODE_ROW    1
#define MSG_CHOICE_MODE_TOUCH_DRAG      2
#define MSG_CHOICE_MODE_COLUMN 3

#define MSG_PAUSE_COURSE    0x277
#define MSG_LEVEL_CLEAR     0x27a
#define MSG_GAME_OVER       0x27d
#define MSG_CONTROLLER_MODE 0x280
#define MSG_SOUND_MODES     0x284

#define MSG_PAUSE_TEXT_A    0x276
#define MSG_PAUSE_TEXT_B    0x279
#define MSG_PAUSE_TEXT_C    0x28b
#define MSG_PAUSE_TEXT_D    0x28f
#define MSG_OPTIONS_MENU_LINES  0x287
#define MSG_OPTIONS_MENU_FOOTER 0x283
#define MSG_COURSE_LABEL           0x28d
#define MSG_COURSE_SUBTITLE        0x28e
#define MSG_STAR_LINE_NON_MAIN     0x21d
#define MSG_CLEAR_LINE             0x28c
#define MSG_CLEAR_LINE_BOWSER_EX   0x2b3
#define MSG_FIRST_SIGN      0x2a
#define MSG_END_OF_SIGNS    0x83
#define MSG_QUIT_MENU       0x290
#define MSG_YES             0x293
#define MSG_SAVING          0x295
#define MSG_SAVED           0x296
#define MSG_DONT_SAVE       0x297
#define MSG_ERASE_ALL_CONFIRM       0x29a
#define MSG_ERASE_ALL_FINAL_CONFIRM 0x29b
#define MSG_ERASING_ALL             0x29c
#define MSG_ERASED_ALL              0x29d
#define MSG_BLANK_TILE      0x2ff
#define MSG_NUM_MAIN_COURSES    0xf
#define MSG_FIRST_SECRET_COURSE 0x15
#define MSG_COURSE_NAMES    0x196
#define MSG_STAR_NAMES      0x1b3
#define MSG_CREDITS         0x24e
#define MSG_SAVE_AUTO_CLOSE_FRAMES 60
#define MSG_CHAR_STAR       0xf0
#define MSG_CHAR_STAR_EMPTY 0xf1
#define MSG_CHAR_SPACER     0x4d
#define MSG_GLYPH_CHAR_OFFSET 0x4000
#define MSG_GLYPH_CHAR_SIZE   0x2000
#define MSG_GLYPH_CHAR_SIZE_EXTENDED 0x3000
#define MSG_SCREEN_SIZE       0x800

#define MSG_TILE_PX           8
#define MSG_TILE_PX_MASK      7
#define MSG_PX_TO_TILES(px)   (((px) + MSG_TILE_PX_MASK) / MSG_TILE_PX)
#define MSG_MAP_COLUMNS       0x20
#define MSG_MAP_POS(row, col) ((row) * MSG_MAP_COLUMNS + (col))
#define MSG_SCREEN_WIDTH      256
#define MSG_SCREEN_CENTER_X   0x7f

#define MSG_GLYPH_FIRST_TILE  0x200
#define MSG_GLYPH_SECOND_BLOCK_TILE 0x280
#define MSG_BOX_OPEN_FROM_X   MSG_SCREEN_CENTER_X
#define MSG_BOX_OPEN_FROM_Y   0x87
#define MSG_COURSE_NAME_SKIP_BYTES 3
#define MSG_BOX_BORDER_TILES  2

#define MSG_BANK_INFO_OFFSET  0x20
#define MSG_BANK_TEXT_OFFSET  0x28
#define MSG_BANK_ENTRIES_OFFSET 0x30

#define MSG_TILE_BYTES        0x20
#define MSG_TILE_WORDS        8
#define MSG_GLYPH_HEIGHT      16
#define MSG_TILE_PAIR_BYTES   0x40
#define MSG_GLYPH_BUFFER_BYTES 0xf00
#define MSG_FONT_SHEET_COLUMNS 0x20
#define MSG_FONT_COL_MASK     0x1f
#define MSG_FONT_ROW_MASK     0xe0
#define MSG_LARGE_FONT_COL_MASK 0xf
#define MSG_LARGE_FONT_ROW_MASK 0xf0
#define MSG_LARGE_FONT_CHAR_OFFSET 0x8000

#define MSG_STICK_THRESHOLD   0x80
#define MSG_CURSOR_OFFSET_X   12
#define MSG_CURSOR_OFFSET_Y   14
#define MSG_TOUCH_STEP_PX     8
#define MSG_TOUCH_DRAG_MAX    16
#define MSG_VS_CHOICE_CHAR_PX 9
#define MSG_WAIT_MARKER_INSET_X 6
#define MSG_WAIT_MARKER_OFFSET_Y 2

#define MSG_BOX_CLOSE_STEP_X  7
#define MSG_BOX_CLOSE_STEP_Y  5
#define MSG_OPEN_LEFT_ARRIVED 1
#define MSG_OPEN_TOP_ARRIVED  2
#define MSG_CURSOR_BLINK_FRAMES 0x10
#define MSG_CHOICE_LINE_PX    16

#define MSG_TALK_MUSIC_VOLUME  SOUND_VOLUME_HALF
#define MSG_MUSIC_DUCK_RATE    0xc999
#define MSG_MUSIC_RESTORE_RATE 0x64cc
#define MSG_STARS_PER_COURSE   7

#define MSG_SCROLL_ROWS       4
#define VS_MSG_YES            0xf
#define VS_MSG_OPTIONS_MENU_FOOTER 8
#define VS_MSG_OPTIONS_MENU_LINES  0xc
#define VS_MSG_RECRUIT        0x18
#define VS_MSG_WINNER         0x20
#define VS_MSG_EXTRA_TILES_A  0x13
#define VS_MSG_EXTRA_TILES_B  0x15
#define VS_MSG_INDENT_PX      12
#define VS_MSG_SOUND_MODES    9

struct msg;
struct DialogMessage {
    u8 pad_000[0x196];
    u8 pad_196;
#ifdef __cplusplus

    static void show_text_box(u32 msg);
    static void prepare_talk();
    static void end_talk();

    static void add_char(u8);
    static void add_char_vs(u8);
    static void add_choice();
    static void add_choice_vs();
    static void add_char_pair();
    static void add_char_pair_vs();
    static void layout_line();
    static void layout_line_vs();
    static int update_window();
    static void refresh_frame();
    static void reset_all_globals();
    static void display_save_menu_text(u16 msgID);
    static void display_level_clear_text(u16 msgID, u8 course);
    static void set_text_globals();
    static void set_text_globals_vs();
    static void load_text();

    static void display_text(int msgID);
    static void display_saving(u16 msgID);
    static void display_pause_text(u16 msgID, u8 course);
    static void display_vs_exit_text(u16 msgID);
    static void display_pause_text_vs(u16 msgID);
    static void display_dont_save_text(u16 msgID);
    static void display_dont_save_text_vs(u16);
    static void display_save_status_text(u16 msgID);
    static void display_options_menu_text(s16 msgID);
    static void display_options_menu_text_vs(s16);
    static void display_controller_mode_text(u16 msgID);
    static void display_star_name_for_star_select(u32 star);
    static void display_course_name_for_star_select(u32 course);
    static void load_text_vs();

    static void display_boot_confirm_text(int);
    static void display_game_over_text(short);
    static void display_centered_message(int);
    static void draw_centered_lines(int, int);
    static void draw_course_title(u32);
    static void display_three_lines(int);
    static void reset_globals();
    static void close_demo_message();
    static void display_credit_text(int);
    static void reset_sub_bg0_screen_map();
    static void open_demo_message();
    static void open_message(int);
    static int should_lower_music();
    static void open_object_message(s16);
    static void add_number();
    static void scroll_text();
    static void draw_glyph_run(int);
    static void draw_line(int);
    static void measure_line(int);
    static void load_player_name_vs(int);
    static void add_number_vs();
    static void scroll_text_vs();
    static void blit_glyph_vs(int, int, u32, void*);
    static void draw_glyph_run_vs(int);
    static void draw_line_vs(int);
    static void measure_line_vs(void*);
    static int update_window_vs();
    static void update_vs();
    static void update_open_message_vs();
    static void display_winner_text_vs(int);
    static void display_player_name_vs(int, int, int);
    static void clear_text_layer_vs(int);
    static void draw_player_name_vs(int, int, int);
    static void display_recruit_text_vs();
    static void display_message_vs(int, int, short, int);
    static void display_centered_message_vs(int);
    static void display_control_settings_text_vs(int);
    static void draw_centered_lines_vs(int, int);
    static void reset_globals_vs();
    static void open_message_vs(int);
#endif
};

#endif
