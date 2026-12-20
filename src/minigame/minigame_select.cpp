#define MINIGM_SOUND_GROUP      0x27
#define MINIGM_SOUND_BANK       5
#define MINIGM_NUM_RECORDS      5
#define MINIGM_FOG_SHIFT        2
#define MINIGM_FOG_OFFSET       0x1000
#define MINIGM_SUB_BG3_PRIORITY 3
#define MINIGM_SUB_BG0_PRIORITY 2
#define MINIGM_BG_SCREEN_OFFSET 4
#define MINIGM_ICON_TILES_W     6
#define MINIGM_ICON_ROW_SKIP    0x1a
#define MINIGM_ICON_ROW_BYTES   0xc0
#define MINIGM_CHAR_ROW_BYTES   0x400
#define MINIGM_ICON_TILES_H     MINIGM_GAMES_PER_GROUP
#define MINIGM_SCREEN_TILES_W   32
#define MINIGM_SLOT_ROW_TILES   (MINIGM_ICON_TILES_H * MINIGM_SCREEN_TILES_W)
#define MINIGM_CHAR_SLOT_BYTES  (MINIGM_ICON_TILES_H * MINIGM_CHAR_ROW_BYTES)
#define MINIGM_SLOT_COLUMNS     4
#define MINIGM_TILE_BYTES       0x20
#define MINIGM_ICON_PLTT_BYTES  0x200
#define MINIGM_NUM_GFX_SLOTS    10
#define MINIGM_ICON_STRIDE      4
#define MINIGM_ANY_BUTTON_MASK  0xfff
#define MINIGM_PAGE1_FIRST_ROW  6
#define MINIGM_PAGE1_LAST_ROW   8
#define MINIGM_PAGE0_LAST_ROW   5
#define MINIGM_RECORD_LABEL_DX  16
#define MINIGM_RECORD_NUMBER_DX 4
#define MINIGM_RECORD_SCORE_DX  0x14
#define MINIGM_TIME_MINUTES_DX  0x10
#define MINIGM_TIME_COLON_DY    8
#define MINIGM_TIME_TENTHS_DX   8
#define MINIGM_TIME_HUNDREDTHS_DX 0x10
#define MINIGM_PERCENT          100u
#define MINIGM_DIGIT_RADIX      10
#define MINIGM_DIGIT_PITCH      8
#define MINIGM_BADGE_DY         0x30
#define MINIGM_TAB_X            24
#define MINIGM_TAB_Y0           0x18
#define MINIGM_TAB_BADGE_Y0     0x28
#define MINIGM_TAB_PITCH        0x30
#define MINIGM_TAB_TOUCH_W      0x30
#define MINIGM_TAB_TOUCH_TOP    2
#define MINIGM_TAB_TOUCH_BOTTOM 0x2e
#define MINIGM_BUMP_START       0xa
#define MINIGM_BUMP_PEAK        0xe
#define MINIGM_EXIT_BUMP_START  0x14
#define MINIGM_EXIT_BUMP_PEAK   0x18
#define MINIGM_BUMP_DIV         16
#define MINIGM_PREV_ARROW_X     80
#define MINIGM_NEXT_ARROW_X     224
#define MINIGM_ARROW_Y          96
#define MINIGM_EXIT_X           232
#define MINIGM_EXIT_Y           160
#define MINIGM_EXIT_HALF        16
#define MINIGM_ARROW_TOUCH_Y0   0x40
#define MINIGM_ARROW_TOUCH_Y1   0x80
#define MINIGM_PREV_TOUCH_X0    0x38
#define MINIGM_PREV_TOUCH_X1    0x58
#define MINIGM_GRID_X           0x40
#define MINIGM_GRID_Y           0x18
#define MINIGM_ROW_X            0x60
#define MINIGM_ROW_Y            0x38
#define MINIGM_CELL_W           0x30
#define MINIGM_CELL_H           0x48
#define MINIGM_GRID_ROWS        2
#define MINIGM_GRID_COLS        3
#define MINIGM_PAGE1_FIRST_GAME 0x18
#define MINIGM_BG_SCROLL_STEP   8
#define MINIGM_NUM_FREE_GAMES   8
#define MINIGM_SCENE_PARAM_MASK 0xff

#include "minigame/minigame_select.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "minigame/minigame_menu_row.h"
#include "minigame/minigame_wipe.h"
#include "engine/display/fader_brightness.h"
#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "game/scene/scene_decls.h"
#include "game/game_decls.h"
#include "engine/debug/debug_output.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_3d_engine.h"
#include "game/scene/scene_base.h"
#include "engine/math/course_random.h"
#include "engine/save/save_file.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "game/player/player_controls.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"

#define MINIGM_NUM_GAMES        36
#define MINIGM_NUM_GROUPS       4
#define MINIGM_GAMES_PER_GROUP  9
#define MINIGM_ALL_UNLOCKED_FLAG 0x80000000
#define MINIGM_BG_PLTT_BYTES    0x200
#define MINIGM_OBJ_PLTT_BYTES   0x100
#define MINIGM_BG0_CHAR_BYTES   0x8000
#define MINIGM_SCREEN_FILL      0x1f
#define MINIGM_SCREEN_FILL_BYTES 0x1000
#define MINIGM_MUSIC_FADE_FRAMES 30
#define MINIGM_SCROLL_DELAY     30
#define MINIGM_PAGE_TURN_FRAMES 18
#define MINIGM_EXIT_FRAMES      28
#define MINIGM_BLINK_PERIOD     0x40
#define MINIGM_BLINK_HALF       0x20
#define MINIGM_TIME_BASE        60u
#define MINIGM_CAPTION_X        128
#define MINIGM_CAPTION_Y        164

#define ASSET_D_2D_MG_BG_MENU1_NCG_BIN     0x004e
#define ASSET_D_2D_MG_BG_MENU2_NCG_BIN     0x0053
#define ASSET_D_2D_MG_BG_MENU_1_NCL_BIN    0x0058
#define ASSET_D_2D_MG_BG_MENU_1_NSC_BIN    0x0059
#define ASSET_D_2D_MG_BG_MENU_2_NCL_BIN    0x005a
#define ASSET_D_2D_MG_MENU_TOUCH_F_NCG_BIN 0x00d5
#define ASSET_D_2D_MG_MENU_TOUCH_G_NCG_BIN 0x00d6
#define ASSET_D_2D_MG_MENU_TOUCH_I_NCG_BIN 0x00d7
#define ASSET_D_2D_MG_MENU_TOUCH_NCG_BIN   0x00d8
#define ASSET_D_2D_MG_MENU_TOUCH_NCL_BIN   0x00d9
#define ASSET_D_2D_MG_MENU_TOUCH_S_NCG_BIN 0x00da

struct OamEntry;

typedef struct Pair {
    int x, y;
} Pair;
struct IconScreenOffsets {
    int v[9];
};

extern u8 g_mg_save_dirty;
extern u8 g_mg_menu_page;
extern MinigameRow g_mg_menu_row;
extern MinigameSaveRecord g_minigame_save;
extern u8 g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern short g_sub_bg3_h_offset;
extern short g_sub_bg0_h_offset;
extern dFdBrightness_c* g_scene_fader;
extern u8 g_wipe_main_screen_only;
extern int g_frame_step;
extern unsigned short g_pad_data_pressed[];

extern "C" {
extern const int s_mini_gm_group_bases[] = { 3, 0, 1, 2 };

extern const int s_mini_gm_bg_files[] = { 80, 79, 81, 82, 85, 84, 86, 87 };

extern const Pair s_mini_gm_record_pos[]
        = { { 0x58, 0x10 }, { 0x88, 0x10 }, { 0xb8, 0x10 }, { 0x58, 0xb0 }, { 0x88, 0xb0 },
            { 0xb8, 0xb0 }, { 0x78, 0x30 }, { 0xa8, 0x30 }, { 0xd8, 0x30 } };

extern const Pair s_mini_gm_badge_pos[]
        = { { 0x58, 0x28 }, { 0x88, 0x28 }, { 0xb8, 0x28 }, { 0x58, 0x70 }, { 0x88, 0x70 },
            { 0xb8, 0x70 }, { 0x78, 0x48 }, { 0xa8, 0x48 }, { 0xd8, 0x48 } };

extern const u32 s_mini_gm_icon_palettes[]
        = { 415, 471, 465, 461, 459, 463, 483, 481, 421, 429, 417, 477, 479, 469, 423, 467, 427, 413,
            431, 475, 433, 419, 473, 425, 437, 447, 449, 443, 441, 453, 439, 445, 455, 435, 457, 451 };

extern const int s_mini_gm_icon_chars[]
        = { 414, 470, 464, 460, 458, 462, 482, 480, 420, 428, 416, 476, 478, 468, 422, 466, 426, 412,
            430, 474, 432, 418, 472, 424, 436, 446, 448, 442, 440, 452, 438, 444, 454, 434, 456, 450 };

struct IconScreenOffsets s_mini_gm_icon_screen_offsets
        = { { 0x68, 0x6e, 0x74, 0x188, 0x18e, 0x194, 0x4e2, 0x4e8, 0x4ee } };

MinigameRow s_mini_gm_rows[] = { { 371, 0, 0x0, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 13, 1, 0 },
                             { 362, 0, 0x10100, 2, 9999, 1, { 12, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 368, 0, 0xa0600, 3, 999999, 0, { 0, 0, 0, 0, 0 }, 11, 1, 0 },
                             { 366, 0, 0x30300, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 13, 1, 0 },
                             { 372, 0, 0x40400, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 15, 1, 0 },
                             { 381, 0, 0xd0500, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 377, 0, 0x60a00, 5, 0, 0, { 1200, 1200, 1200, 1200, 1200 }, 12, 1, 0 },
                             { 390, 0, 0x171300, 0, 0, 1, { 0, 0, 0, 0, 0 }, 19, 2, 0 },
                             { 370, 0, 0x140800, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 11, 1, 0 },
                             { 379, 0, 0x50900, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 376, 0, 0x20200, 3, 999999, 0, { 0, 0, 0, 0, 0 }, 10, 2, 0 },
                             { 387, 0, 0x130b00, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 14, 1, 0 },
                             { 384, 0, 0xc0c00, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 16, 1, 0 },
                             { 383, 0, 0x90d00, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 378, 0, 0xe0e00, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 14, 1, 0 },
                             { 380, 0, 0x160f00, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 8, 1, 0 },
                             { 374, 0, 0x101000, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 12, 2, 0 },
                             { 364, 0, 0x111100, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 389, 0, 0x121200, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 20, 2, 0 },
                             { 367, 0, 0x70700, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 6, 0, 0 },
                             { 373, 0, 0x1c1c01, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 15, 1, 0 },
                             { 388, 0, 0x151500, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 376, 0, 0x221601, 3, 999999, 0, { 0, 0, 0, 0, 0 }, 10, 2, 0 },
                             { 361, 0, 0xb1700, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 17, 2, 0 },
                             { 371, 0, 0x181802, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 13, 1, 0 },
                             { 382, 0, 0x191901, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 369, 0, 0x1a1a01, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 10, 1, 0 },
                             { 386, 0, 0xf1b00, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 18, 2, 0 },
                             { 375, 0, 0x1f1f01, 3, 999999, 0, { 0, 0, 0, 0, 0 }, 12, 2, 0 },
                             { 363, 0, 0x1d1d01, 2, 9999, 1, { 15, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 378, 0, 0x1e1e01, 3, 9999, 0, { 0, 0, 0, 0, 0 }, 14, 1, 0 },
                             { 365, 0, 0x1b1400, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 8, 2, 0 },
                             { 385, 0, 0x202001, 3, 999999, 0, { 0, 0, 0, 0, 0 }, 16, 1, 0 },
                             { 364, 0, 0x212101, 2, 9999, 1, { 10, 0, 0, 0, 0 }, 9, 2, 0 },
                             { 377, 0, 0x82201, 5, 0, 0, { 2400, 2400, 2400, 2400, 2400 }, 12, 1, 0 },
                             { 380, 0, 0x232301, 1, 9999, 0, { 0, 0, 0, 0, 0 }, 7, 2, 0 } };

OamEntry s_mini_gm_group_tab6[9] = { { 0x00f1, 0x81f1, 0x200e, 0x0000 }, { 0x00e8, 0x81e8, 0x401a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x401e, 0x0000 }, { 0x4008, 0x81e8, 0x409a, 0x0000 },
                                    { 0x0008, 0x4008, 0x409e, 0x0000 }, { 0x00e8, 0x81e8, 0x7000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x7004, 0x0000 }, { 0x4008, 0x81e8, 0x7080, 0x0000 },
                                    { 0x0008, 0x4008, 0x7084, 0xffff } };
OamEntry s_mini_gm_group_tab1[9] = { { 0x00f1, 0x81f1, 0x100a, 0x0000 }, { 0x00e8, 0x81e8, 0x601a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x601e, 0x0000 }, { 0x4008, 0x81e8, 0x609a, 0x0000 },
                                    { 0x0008, 0x4008, 0x609e, 0x0000 }, { 0x00e8, 0x81e8, 0x4000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x4004, 0x0000 }, { 0x4008, 0x81e8, 0x4080, 0x0000 },
                                    { 0x0008, 0x4008, 0x4084, 0xffff } };
OamEntry s_mini_gm_group_tab4[9] = { { 0x00f1, 0x81f1, 0x5016, 0x0000 }, { 0x00e8, 0x81e8, 0x401a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x401e, 0x0000 }, { 0x4008, 0x81e8, 0x409a, 0x0000 },
                                    { 0x0008, 0x4008, 0x409e, 0x0000 }, { 0x00e8, 0x81e8, 0x7000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x7004, 0x0000 }, { 0x4008, 0x81e8, 0x7080, 0x0000 },
                                    { 0x0008, 0x4008, 0x7084, 0xffff } };
OamEntry s_mini_gm_group_tab3[9] = { { 0x00f1, 0x81f1, 0x3012, 0x0000 }, { 0x00e8, 0x81e8, 0x601a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x601e, 0x0000 }, { 0x4008, 0x81e8, 0x609a, 0x0000 },
                                    { 0x0008, 0x4008, 0x609e, 0x0000 }, { 0x00e8, 0x81e8, 0x4000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x4004, 0x0000 }, { 0x4008, 0x81e8, 0x4080, 0x0000 },
                                    { 0x0008, 0x4008, 0x4084, 0xffff } };
OamEntry s_mini_gm_group_tab2[9] = { { 0x00f1, 0x81f1, 0x200e, 0x0000 }, { 0x00e8, 0x81e8, 0x601a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x601e, 0x0000 }, { 0x4008, 0x81e8, 0x609a, 0x0000 },
                                    { 0x0008, 0x4008, 0x609e, 0x0000 }, { 0x00e8, 0x81e8, 0x4000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x4004, 0x0000 }, { 0x4008, 0x81e8, 0x4080, 0x0000 },
                                    { 0x0008, 0x4008, 0x4084, 0xffff } };
OamEntry s_mini_gm_group_tab5[9] = { { 0x00f1, 0x81f1, 0x100a, 0x0000 }, { 0x00e8, 0x81e8, 0x401a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x401e, 0x0000 }, { 0x4008, 0x81e8, 0x409a, 0x0000 },
                                    { 0x0008, 0x4008, 0x409e, 0x0000 }, { 0x00e8, 0x81e8, 0x7000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x7004, 0x0000 }, { 0x4008, 0x81e8, 0x7080, 0x0000 },
                                    { 0x0008, 0x4008, 0x7084, 0xffff } };
OamEntry s_mini_gm_group_tab0[9] = { { 0x00f1, 0x81f1, 0x5016, 0x0000 }, { 0x00e8, 0x81e8, 0x601a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x601e, 0x0000 }, { 0x4008, 0x81e8, 0x609a, 0x0000 },
                                    { 0x0008, 0x4008, 0x609e, 0x0000 }, { 0x00e8, 0x81e8, 0x4000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x4004, 0x0000 }, { 0x4008, 0x81e8, 0x4080, 0x0000 },
                                    { 0x0008, 0x4008, 0x4084, 0xffff } };
OamEntry s_mini_gm_group_tab7[9] = { { 0x00f1, 0x81f1, 0x3012, 0x0000 }, { 0x00e8, 0x81e8, 0x401a, 0x0000 },
                                    { 0x80e8, 0x8008, 0x401e, 0x0000 }, { 0x4008, 0x81e8, 0x409a, 0x0000 },
                                    { 0x0008, 0x4008, 0x409e, 0x0000 }, { 0x00e8, 0x81e8, 0x7000, 0x0000 },
                                    { 0x80e8, 0x8008, 0x7004, 0x0000 }, { 0x4008, 0x81e8, 0x7080, 0x0000 },
                                    { 0x0008, 0x4008, 0x7084, 0xffff } };
OamEntry s_mini_gm_exit_button_oam[1] = { { 0x00e0, 0xc1e0, 0x0198, 0xffff } };
OamEntry s_mini_gm_page_arrow1[1] = { { 0x80e0, 0xc1f0, 0x0194, 0xffff } };
OamEntry s_mini_gm_page_arrow0[1] = { { 0x80e0, 0xc1f0, 0x0190, 0xffff } };
OamEntry s_mini_gm_digit9[1] = { { 0x80f8, 0x01fc, 0x408f, 0xffff } };
OamEntry s_mini_gm_digit8[1] = { { 0x80f8, 0x01fc, 0x408e, 0xffff } };
OamEntry s_mini_gm_digit7[1] = { { 0x80f8, 0x01fc, 0x408d, 0xffff } };
OamEntry s_mini_gm_digit6[1] = { { 0x80f8, 0x01fc, 0x408c, 0xffff } };
OamEntry s_mini_gm_digit5[1] = { { 0x80f8, 0x01fc, 0x408b, 0xffff } };
OamEntry s_mini_gm_digit4[1] = { { 0x80f8, 0x01fc, 0x408a, 0xffff } };
OamEntry s_mini_gm_digit3[1] = { { 0x80f8, 0x01fc, 0x4089, 0xffff } };
OamEntry s_mini_gm_digit2[1] = { { 0x80f8, 0x01fc, 0x4088, 0xffff } };
OamEntry s_mini_gm_digit1[1] = { { 0x80f8, 0x01fc, 0x4087, 0xffff } };
OamEntry s_mini_gm_digit0[1] = { { 0x80f8, 0x01fc, 0x4086, 0xffff } };
OamEntry s_mini_gm_record_label4[1] = { { 0x00fc, 0x01fc, 0x70b4, 0xffff } };
OamEntry s_mini_gm_record_label3[1] = { { 0x00fc, 0x01fc, 0x7094, 0xffff } };
OamEntry s_mini_gm_record_label2[1] = { { 0x00f8, 0x41f8, 0x6095, 0xffff } };
OamEntry s_mini_gm_record_label1[1] = { { 0x00f8, 0x41f8, 0x6092, 0xffff } };
OamEntry s_mini_gm_record_label0[1] = { { 0x00f8, 0x41f8, 0x6090, 0xffff } };
OamEntry s_mini_gm_new_badge_sprite0[2]
        = { { 0x40f8, 0x81e0, 0x60c6, 0x0000 }, { 0x40f8, 0x8000, 0x60ca, 0xffff } };
OamEntry s_mini_gm_new_badge_sprite1[2]
        = { { 0x40f8, 0x81e0, 0x00c6, 0x0000 }, { 0x40f8, 0x8000, 0x00ca, 0xffff } };
OamEntry s_mini_gm_saving_caption_oam[8]
        = { { 0x40f8, 0x8180, 0x4140, 0x0000 }, { 0x40f8, 0x81a0, 0x4144, 0x0000 },
            { 0x40f8, 0x81c0, 0x4148, 0x0000 }, { 0x40f8, 0x81e0, 0x414c, 0x0000 },
            { 0x40f8, 0x8000, 0x4150, 0x0000 }, { 0x40f8, 0x8020, 0x4154, 0x0000 },
            { 0x40f8, 0x8040, 0x4158, 0x0000 }, { 0x40f8, 0x8060, 0x415c, 0xffff } };
OamEntry s_mini_gm_caption_oam[10]
        = { { 0x40f8, 0x8180, 0x4100, 0x0000 }, { 0x40f8, 0x81a0, 0x4104, 0x0000 },
            { 0x40f8, 0x81c0, 0x4108, 0x0000 }, { 0x40f8, 0x81e0, 0x410c, 0x0000 },
            { 0x40f8, 0x8000, 0x4110, 0x0000 }, { 0x40f8, 0x8020, 0x4114, 0x0000 },
            { 0x40f8, 0x8040, 0x4118, 0x0000 }, { 0x40f8, 0x8060, 0x411c, 0xffff },
            { 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000 } };

OamEntry* s_mini_gm_group_tabs[] = {
    s_mini_gm_group_tab0, s_mini_gm_group_tab1, s_mini_gm_group_tab2, s_mini_gm_group_tab3,
    s_mini_gm_group_tab4, s_mini_gm_group_tab5, s_mini_gm_group_tab6, s_mini_gm_group_tab7,
};
OamEntry* s_mini_gm_exit_button = s_mini_gm_exit_button_oam;
OamEntry* s_mini_gm_page_arrows[] = { s_mini_gm_page_arrow0, s_mini_gm_page_arrow1 };
OamEntry* s_mini_gm_digits[] = {
    s_mini_gm_digit0, s_mini_gm_digit1, s_mini_gm_digit2, s_mini_gm_digit3, s_mini_gm_digit4,
    s_mini_gm_digit5, s_mini_gm_digit6, s_mini_gm_digit7, s_mini_gm_digit8, s_mini_gm_digit9,
};
OamEntry* s_mini_gm_record_labels[] = {
    s_mini_gm_record_label0, s_mini_gm_record_label1, s_mini_gm_record_label2,
    s_mini_gm_record_label3, s_mini_gm_record_label4,
};
OamEntry* s_mini_gm_new_badge[] = { s_mini_gm_new_badge_sprite0, s_mini_gm_new_badge_sprite1 };
OamEntry* s_mini_gm_saving_caption = s_mini_gm_saving_caption_oam;
OamEntry* s_mini_gm_caption = s_mini_gm_caption_oam;
}
void set_minigame_record(int table, int index, int value);
int get_minigame_record(int table, int index);
void mark_minigame_seen(int minigame);
int is_minigame_unseen(int minigame);
int is_minigame_unlocked(int minigame);
extern "C" void* load_file(int id);
extern "C" void decompress_lz16(void* src, void* dst);

dScMiniGm_c* d_sc_mini_gm_c_class_init()
{
    return new dScMiniGm_c();
}

s32 dScMiniGm_c::init_resources()
{
    int i, j;
    const MinigameRow* tbl;
    int i2;
    int flag;
    int j2, j3;
    const MinigameRow* tbl2;
    volatile u16 char_fill;
    volatile u16 scr_fill;
    char* dst;
    void* f;

    load_text_narcs();
    load_archive(0);
    g_wipe_main_screen_only = 0;
    Audio::load_group_and_set_bank(MINIGM_SOUND_GROUP, MINIGM_SOUND_BANK);
    disable3_d_engines();

    if (!(g_save_block.mg.unlocked & MINIGM_ALL_UNLOCKED_FLAG)) {
        tbl = s_mini_gm_rows;
        for (i = 0; i < MINIGM_NUM_GAMES; i++) {
            for (j = 0; j < MINIGM_NUM_RECORDS; j++) {
                set_record(i, j, tbl->record_defaults.v[j]);
            }
            tbl++;
        }
        g_save_block.mg.unlocked |= MINIGM_ALL_UNLOCKED_FLAG;
        g_mg_save_dirty = 1;
    }

    tbl2 = s_mini_gm_rows;
    for (i2 = 0; i2 < MINIGM_NUM_GAMES; i2++) {
        flag = 0;
        if (tbl2->score_cap != 0) {
            if (tbl2->own_records == 1) {
                if ((u32)get_record(i2, 0) > (u32)tbl2->score_cap) {
                    flag = 1;
                }
            } else {
                for (j2 = 0; j2 < MINIGM_NUM_RECORDS; j2++) {
                    if ((u32)get_record(i2, j2) > (u32)tbl2->score_cap) {
                        flag = 1;
                    }
                }
            }
        }
        if (flag != 0) {
            for (j3 = 0; j3 < MINIGM_NUM_RECORDS; j3++) {
                set_record(i2, j3, tbl2->record_defaults.v[j3]);
            }
            g_mg_save_dirty = 1;
        }
        tbl2++;
    }

    if (g_mg_menu_page == 1) {
        m_sub_bg_scroll_x = DEG(0.967);
    } else {
        m_sub_bg_scroll_x = 0;
    }
    m_gfx_slot = 0;

    Gfx::disable_all_banks();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetBankForTex(GX_VRAM_TEX_0_A);
    GX_SetBankForBG(GX_VRAM_BG_128_B);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_F);

    g_main_screen_layers
            &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3
                 | DISPLAY_LAYER_OBJ);
    g_sub_screen_layers
            &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3
                 | DISPLAY_LAYER_OBJ);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_DispOn();
    GXS_DispOn();
    G3X_SetFog(false, 0, MINIGM_FOG_SHIFT, MINIGM_FOG_OFFSET);
    initialise_vram_globals();
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    clear_debug_font_loaded();

    G2_SetBG2Priority(1);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x10000
    );
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    set_bg2_offset(0, 0);

    f = load_file(ASSET_D_2D_MG_BG_MENU1_NCG_BIN);
    decompress_lz16(f, G2_GetBG2CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_MENU_1_NCL_BIN);
    DC_FlushRange(f, MINIGM_BG_PLTT_BYTES);
    GX_LoadBGPltt(f, 0, MINIGM_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_MENU_1_NSC_BIN);
    decompress_lz16(f, G2_GetBG2ScrPtr());
    deallocate(f);

    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_S_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_I_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_G_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_F_NCG_BIN);
    } else {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_NCG_BIN);
    }
    decompress_lz16(f, G2_GetOBJCharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_MENU_TOUCH_NCL_BIN);
    DC_FlushRange(f, MINIGM_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(f, 0, MINIGM_OBJ_PLTT_BYTES);
    deallocate(f);

    G2S_SetBG2Priority(1);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x04000
    );
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    set_sub_bg2_offset(0, 0);

    G2S_SetBG3Priority(MINIGM_SUB_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x04000
    );
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(m_sub_bg_scroll_x, 0);
    set_sub_bg3_offset(m_sub_bg_scroll_x, 0);

    f = load_file(ASSET_D_2D_MG_BG_MENU2_NCG_BIN);
    decompress_lz16(f, G2S_GetBG2CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_MENU_2_NCL_BIN);
    DC_FlushRange(f, MINIGM_BG_PLTT_BYTES);
    GXS_LoadBGPltt(f, 0, MINIGM_BG_PLTT_BYTES);
    deallocate(f);

    G2S_SetBG0Priority(MINIGM_SUB_BG0_PRIORITY);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_23
    );
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(m_sub_bg_scroll_x, 0);
    set_sub_bg0_offset(m_sub_bg_scroll_x, 0);

    dst = (char*)G2S_GetBG0CharPtr();
    char_fill = 0;
    MI_CpuFill16(dst, char_fill, MINIGM_BG0_CHAR_BYTES);
    dst = (char*)G2S_GetBG0ScrPtr();
    scr_fill = MINIGM_SCREEN_FILL;
    MI_CpuFill16(dst, scr_fill, MINIGM_SCREEN_FILL_BYTES);

    load_group_icons();

    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_S_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_I_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_G_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_F_NCG_BIN);
    } else {
        f = load_file(ASSET_D_2D_MG_MENU_TOUCH_NCG_BIN);
    }
    decompress_lz16(f, G2S_GetOBJCharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_MENU_TOUCH_NCL_BIN);
    DC_FlushRange(f, MINIGM_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(f, 0, MINIGM_OBJ_PLTT_BYTES);
    deallocate(f);

    m_page_flipped = 0;
    m_arrow_bob_phase = 0;
    m_prev_page_timer = 0;
    m_next_page_timer = 0;
    m_exit_timer = 0;
    m_icon_blink_phase = 0;
    m_start_level = 0;
    m_unused_word_a = 0;
    m_unused_word_b = 0;
    m_unused_word_c = 0;
    m_scroll_delay = 0;
    m_group_base = g_mg_group_base;
    m_exiting = 0;

    if (g_mg_save_dirty == 1) {
        g_soft_reset_disabled = 1;
    }
    g_frame_step = 1;
    if (g_mini_gm_launched_game != 0) {
        dScene_c::set_faders(&g_scene_wipe);
    }

    g_mini_gm_launched_game = 0;
    g_main_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_main_screen_layers &= ~DISPLAY_LAYER_BG1;
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
    g_sub_screen_layers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    Audio::load_and_set_music_layer1(NCS_BGM_PLAYROOM);
    return 1;
}

void dScMiniGm_c::load_group_icons()
{
    int i;
    int row_b;
    int j;
    int n1;
    int n2;
    int m;
    int copy_len;
    int flush_size;
    int pltt_size;
    int p_init;
    int q_init;
    int reset_val;
    volatile u16 val_a;
    volatile u16 val_b;
    struct IconScreenOffsets tbl;
    void* f;
    int fill;
    int nbytes;
    int t;

    f = load_file(s_mini_gm_bg_files[g_mg_group_base]);
    decompress_lz16(f, G2S_GetBG2ScrPtr());
    deallocate(f);

    f = load_file(s_mini_gm_bg_files[g_mg_group_base + MINIGM_BG_SCREEN_OFFSET]);
    decompress_lz16(f, G2S_GetBG3ScrPtr());
    deallocate(f);

    i = 0;
    j = 0;
    n2 = 0;
    q_init = 0;
    n1 = 0;
    m = 0;
    p_init = 0;
    reset_val = 0;
    copy_len = MINIGM_ICON_ROW_BYTES;
    flush_size = MINIGM_ICON_PLTT_BYTES;
    t = MINIGM_TILE_BYTES;
    fill = MINIGM_SCREEN_FILL;
    nbytes = sizeof(u16);
    pltt_size = t;

    do {
        tbl = s_mini_gm_icon_screen_offsets;
        if (is_unlocked(g_mg_group_base + j) == 0) {
            int off;
            int row;
            int col;
            int dest_off;
            char* scr;

            off = tbl.v[i];
            row = n1;
            do {
                col = n2;
                dest_off = off << 1;
                do {
                    char* dstp;
                    scr = (char*)G2S_GetBG0ScrPtr();
                    dstp = scr + dest_off;
                    dstp = dest_off ? dstp : dstp;
                    val_a = (u16)fill;
                    MI_CpuFill16(dstp, val_a, nbytes);
                    dest_off += sizeof(u16);
                    off += 1;
                    col += 1;
                } while (col < MINIGM_ICON_TILES_W);
                off += MINIGM_ICON_ROW_SKIP;
                row += 1;
            } while (row < MINIGM_GAMES_PER_GROUP);
        } else {
            int row;
            int dest_off;
            int idx;
            char* ch;
            char* scr;
            int off;
            int q;
            int p;

            f = load_file(s_mini_gm_icon_chars[g_mg_group_base + j]);
            decompress_lz16(f, (char*)G2S_GetBG0CharPtr() + MINIGM_BG0_CHAR_BYTES);
            deallocate(f);

            row = m;
            dest_off = row;
            do {
                idx = m_gfx_slot;
                ch = (char*)G2S_GetBG0CharPtr();
                scr = ch + (idx / MINIGM_SLOT_COLUMNS) * MINIGM_CHAR_SLOT_BYTES
                        + (idx % MINIGM_SLOT_COLUMNS) * MINIGM_ICON_ROW_BYTES + dest_off;
                ch = (char*)G2S_GetBG0CharPtr();
                MI_CpuCopy32(ch + MINIGM_BG0_CHAR_BYTES + dest_off, scr, copy_len);
                dest_off += MINIGM_CHAR_ROW_BYTES;
            } while (++row < MINIGM_GAMES_PER_GROUP);

            f = load_file(s_mini_gm_icon_palettes[g_mg_group_base + j]);
            DC_FlushRange(f, flush_size);
            GXS_LoadBGPltt(f, m_gfx_slot << 5, pltt_size);
            deallocate(f);

            m_gfx_slots[i] = m_gfx_slot;

            off = tbl.v[i];
            row_b = p_init;
            p = p_init;
            do {
                q = q_init;
                dest_off = off << 1;
                do {
                    char* dstp;
                    idx = m_gfx_slot;
                    scr = (char*)G2S_GetBG0ScrPtr();
                    dstp = scr + dest_off;
                    dstp = idx ? dstp : dstp;
                    val_b = (u16)(q
                                  + (p
                                     + ((idx % MINIGM_SLOT_COLUMNS) * MINIGM_ICON_TILES_W
                                        + ((idx / MINIGM_SLOT_COLUMNS) * MINIGM_SLOT_ROW_TILES + (idx << 12)))
                                  ));
                    MI_CpuFill16(dstp, val_b, nbytes);
                    dest_off += sizeof(u16);
                    off += 1;
                    q += 1;
                } while (q < MINIGM_ICON_TILES_W);
                off += MINIGM_ICON_ROW_SKIP;
                p += MINIGM_TILE_BYTES;
                row_b += 1;
            } while (row_b < MINIGM_GAMES_PER_GROUP);

            {
                m_gfx_slot++;
                if (m_gfx_slot >= MINIGM_NUM_GFX_SLOTS)
                    m_gfx_slot = reset_val;
            }
        }
        j += MINIGM_ICON_STRIDE;
        i += 1;
    } while (i < MINIGM_GAMES_PER_GROUP);
}

void dScMiniGm_c::load_icon_palette(int index)
{
    void* file = load_file(s_mini_gm_icon_palettes[index]);
    DC_FlushRange(file, MINIGM_ICON_PLTT_BYTES);
    u32 slot = m_gfx_slots[index / 4];
    GXS_LoadBGPltt((u16*)file + 16, slot << 5, MINIGM_TILE_BYTES);
    deallocate(file);
}

s32 dScMiniGm_c::cleanup_resources()
{
    if (g_mg_last_selected[0] >= 0) {
        clear_new(g_mg_last_selected[0]);
    }
    Audio::unset_player_voice_group();
    return 1;
}

s32 dScMiniGm_c::behavior()
{
    if ((g_pad_data_pressed[g_active_player_slot << 1] & MINIGM_ANY_BUTTON_MASK) != 0) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    }
    if (g_mg_save_dirty == 1) {
        save_if_dirty();
        return 1;
    }
    random_int_internal(&g_minigame_rng.value);
    random_int_internal(&g_actor_rng.value);

    if (m_prev_page_timer > 0) {
        m_prev_page_timer -= 1;
        if (m_prev_page_timer == 0) {
            g_mg_menu_page = 0;
            m_page_flipped = 1;
        }
    } else if (m_next_page_timer > 0) {
        m_next_page_timer -= 1;
        if (m_next_page_timer == 0) {
            g_mg_menu_page = 1;
            m_page_flipped = 1;
        }
    } else if (m_exit_timer > 1) {
        m_exit_timer -= 1;
        if (m_exit_timer == 1) {
            dScene_c::set_and_stop_color_fader();
            exit_minigame_menu();
            Audio::stop_loaded_music_layer1(MINIGM_MUSIC_FADE_FRAMES);
            m_exiting = 1;
            return 1;
        }
    } else {
        m_arrow_bob_phase += 1;
        if (m_arrow_bob_phase >= MINIGM_BLINK_PERIOD)
            m_arrow_bob_phase = 0;
        m_icon_blink_phase += 1;
        if (m_icon_blink_phase >= MINIGM_BLINK_PERIOD)
            m_icon_blink_phase = 0;
    }
    update_group_tabs();
    update_page_arrows();
    update_game_select();
    update_exit_button();
    update_page_scroll();
    return 1;
}

void dScMiniGm_c::draw_records()
{
    int end;
    int i;
    int type;
    int x, y;
    int val_value;
    unsigned int u;
    unsigned int major;
    unsigned int rem;
    unsigned int pct;

    if (m_page_flipped == 1)
        return;

    if (g_mg_menu_page == 1) {
        end = MINIGM_PAGE1_LAST_ROW;
        i = MINIGM_PAGE1_FIRST_ROW;
    } else {
        end = MINIGM_PAGE0_LAST_ROW;
        i = 0;
    }
    for (; i <= end; i++) {
        if (is_unlocked(g_mg_group_base + i * 4) != 0) {
            type = s_mini_gm_rows[g_mg_group_base + i * 4].scoring_mode;
            if (type != 0) {
                if (type == 1) {
                    y = s_mini_gm_record_pos[i].y;
                    x = s_mini_gm_record_pos[i].x;
                    g_oam::render_sub(s_mini_gm_record_labels[0], x - MINIGM_RECORD_LABEL_DX, y, -1, 0);
                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    draw_number(x - MINIGM_RECORD_NUMBER_DX, y, val_value);
                } else if (type == 2) {
                    y = s_mini_gm_record_pos[i].y;
                    x = s_mini_gm_record_pos[i].x;
                    g_oam::render_sub(s_mini_gm_record_labels[1], x - MINIGM_RECORD_LABEL_DX, y, -1, 0);
                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    draw_number(x - MINIGM_RECORD_NUMBER_DX, y, val_value);
                } else if (type == 4) {
                    y = s_mini_gm_record_pos[i].y;
                    x = s_mini_gm_record_pos[i].x;
                    g_oam::render_sub(s_mini_gm_record_labels[2], x - MINIGM_RECORD_LABEL_DX, y, -1, 0);
                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    draw_number(x - MINIGM_RECORD_NUMBER_DX, y, val_value);
                } else if (type == 3) {
                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    x = s_mini_gm_record_pos[i].x;
                    y = s_mini_gm_record_pos[i].y;
                    draw_number(x - MINIGM_RECORD_SCORE_DX, y, val_value);
                } else if (type == 5) {
                    y = s_mini_gm_record_pos[i].y;
                    x = s_mini_gm_record_pos[i].x;
                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    u = val_value;
                    major = u / MINIGM_TIME_BASE;
                    draw_number(x - MINIGM_TIME_MINUTES_DX, y, major);
                    g_oam::render_sub(s_mini_gm_record_labels[4], x, y - MINIGM_TIME_COLON_DY, -1, 0);

                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    u = val_value;
                    rem = u % MINIGM_TIME_BASE;
                    pct = rem * MINIGM_PERCENT;
                    draw_number(x + MINIGM_TIME_TENTHS_DX, y, pct / (MINIGM_TIME_BASE * MINIGM_DIGIT_RADIX));

                    val_value = get_record(g_mg_group_base + i * 4, 0);
                    u = val_value;
                    rem = u % MINIGM_TIME_BASE;
                    pct = rem * MINIGM_PERCENT / MINIGM_TIME_BASE;
                    draw_number(x + MINIGM_TIME_HUNDREDTHS_DX, y, pct % MINIGM_DIGIT_RADIX);
                }
            }
        }
    }
}

void dScMiniGm_c::draw_number(int x, int y, int val_value)
{
    if (val_value == 0) {
        g_oam::render_sub(s_mini_gm_digits[0], x, y, -1, 0);
        return;
    }
    int n = 1;
    {
        int q = val_value;
        while (q >= MINIGM_DIGIT_RADIX) {
            q = q / MINIGM_DIGIT_RADIX;
            n++;
        }
    }
    int xx = (n - 1) * 8;
    if (val_value <= 0)
        return;
    do {
        int dig = val_value % MINIGM_DIGIT_RADIX;
        g_oam::render_sub(s_mini_gm_digits[dig], x + xx, y, -1, 0);
        val_value = val_value / MINIGM_DIGIT_RADIX;
        xx -= MINIGM_DIGIT_PITCH;
    } while (val_value > 0);
}

void dScMiniGm_c::draw_new_badges()
{
    int g = m_icon_blink_phase >= MINIGM_BLINK_HALF;
    int start, end;
    if (g_mg_menu_page == 1) {
        start = MINIGM_PAGE1_FIRST_ROW;
        end = MINIGM_PAGE1_LAST_ROW;
    } else {
        start = 0;
        end = MINIGM_PAGE0_LAST_ROW;
    }
    if (m_page_flipped == 1)
        return;
    int i;
    for (i = start; i <= end; i++) {
        if (is_unlocked(g_mg_group_base + i * 4) == 0)
            continue;
        if (is_new(g_mg_group_base + i * 4) == 0)
            continue;
        g_oam::render_sub(
                s_mini_gm_new_badge[g],
                s_mini_gm_badge_pos[i].x,
                s_mini_gm_badge_pos[i].y + MINIGM_BADGE_DY,
                -1,
                0
        );
    }
}

s32 dScMiniGm_c::render()
{
    int i;
    int blink;
    int y1;
    int y0;
    int t;
    int scale;

    if (g_mg_save_dirty == 1) {
        g_oam::render(
                0,
                s_mini_gm_saving_caption,
                MINIGM_CAPTION_X,
                MINIGM_CAPTION_Y,
                -1,
                0,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    } else {
        g_oam::render(
                0, s_mini_gm_caption, MINIGM_CAPTION_X, MINIGM_CAPTION_Y, -1, 0, FX32_ONE, FX32_ONE, 0, -1
        );
    }

    y0 = MINIGM_TAB_Y0;
    y1 = MINIGM_TAB_BADGE_Y0;
    for (i = 0; i < MINIGM_NUM_GROUPS; i++) {
        int k = i;
        int j;
        if (m_icon_blink_phase >= MINIGM_BLINK_HALF)
            blink = 1;
        else
            blink = 0;
        for (j = 0; j < MINIGM_GAMES_PER_GROUP; j++) {
            if (is_unlocked(s_mini_gm_group_bases[i] + j * 4) != 0
                && is_new(j * 4 + s_mini_gm_group_bases[i]) != 0) {
                g_oam::render_sub(s_mini_gm_new_badge[blink], MINIGM_TAB_X, y1, -1, 0);
                break;
            }
        }
        if (m_group_base != s_mini_gm_group_bases[i])
            k += MINIGM_NUM_GROUPS;
        g_oam::render_sub(s_mini_gm_group_tabs[k], MINIGM_TAB_X, y0, -1, 0);
        y1 += MINIGM_TAB_PITCH;
        y0 += MINIGM_TAB_PITCH;
    }

    if (m_page_flipped == 0) {
        if (g_mg_menu_page != 0) {
            t = m_prev_page_timer;
            if (t < MINIGM_BUMP_START)
                scale = FX32_CONST(1.0);
            else if (t < MINIGM_BUMP_PEAK)
                scale = (((t - MINIGM_BUMP_START) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
            else
                scale = (((MINIGM_PAGE_TURN_FRAMES - t) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
            if (m_arrow_bob_phase < MINIGM_BLINK_HALF)
                g_oam::render(
                        1,
                        s_mini_gm_page_arrows[0],
                        MINIGM_PREV_ARROW_X - m_arrow_bob_phase / 2,
                        MINIGM_ARROW_Y,
                        -1,
                        0,
                        scale,
                        0
                );
            else
                g_oam::render(
                        1,
                        s_mini_gm_page_arrows[0],
                        MINIGM_PREV_ARROW_X - (MINIGM_BLINK_PERIOD - m_arrow_bob_phase) / 2,
                        MINIGM_ARROW_Y,
                        -1,
                        0,
                        scale,
                        0
                );
        } else if (has_second_page() != 0) {
            t = m_next_page_timer;
            if (t < MINIGM_BUMP_START)
                scale = FX32_CONST(1.0);
            else if (t < MINIGM_BUMP_PEAK)
                scale = (((t - MINIGM_BUMP_START) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
            else
                scale = (((MINIGM_PAGE_TURN_FRAMES - t) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
            if (m_arrow_bob_phase < MINIGM_BLINK_HALF)
                g_oam::render(
                        1,
                        s_mini_gm_page_arrows[1],
                        m_arrow_bob_phase / 2 + MINIGM_NEXT_ARROW_X,
                        MINIGM_ARROW_Y,
                        -1,
                        0,
                        scale,
                        0
                );
            else
                g_oam::render(
                        1,
                        s_mini_gm_page_arrows[1],
                        (MINIGM_BLINK_PERIOD - m_arrow_bob_phase) / 2 + MINIGM_NEXT_ARROW_X,
                        MINIGM_ARROW_Y,
                        -1,
                        0,
                        scale,
                        0
                );
        }
    }

    draw_records();
    draw_new_badges();

    t = m_exit_timer;
    if (t < MINIGM_EXIT_BUMP_START)
        scale = FX32_CONST(1.0);
    else if (t < MINIGM_EXIT_BUMP_PEAK)
        scale = (((t - MINIGM_EXIT_BUMP_START) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
    else
        scale = (((MINIGM_EXIT_FRAMES - t) << 12) / MINIGM_BUMP_DIV) + FX32_ONE;
    g_oam::render(1, s_mini_gm_exit_button, MINIGM_EXIT_X, MINIGM_EXIT_Y, -1, 0, scale, 0);
    return 1;
}

void dScMiniGm_c::on_pending_destroy()
{ }

void dScMiniGm_c::update_group_tabs()
{
    if (g_scene_fader->is_at_start() == 0)
        return;
    if (m_exiting != 0)
        return;
    if (m_page_flipped == 1)
        return;
    if (m_prev_page_timer > 0)
        return;
    if (m_next_page_timer > 0)
        return;
    if (m_exit_timer > 0)
        return;

    if (m_scroll_delay > 0) {
        m_scroll_delay--;
        if (m_scroll_delay == 0) {
            int group_base = m_group_base;
            if (group_base != g_mg_group_base) {
                g_mg_group_base = group_base;
                load_group_icons();
                m_scroll_delay = MINIGM_SCROLL_DELAY;
            }
        }
    }

    {
        int flag = 0;
        unsigned char idx = g_active_player_slot;
        unsigned char v = g_touch_info[idx].held;
        if (v != 0) {
            if (g_touch_info[idx].edge != 0)
                flag = 1;
        }
        if (flag != 0 || (m_scroll_delay <= 0 && v != 0)) {
            int i;
            int lo;
            int hi;
            for (i = 0, lo = MINIGM_TAB_TOUCH_TOP, hi = MINIGM_TAB_TOUCH_BOTTOM; i < MINIGM_NUM_GROUPS;
                 i++, lo += MINIGM_TAB_PITCH, hi += MINIGM_TAB_PITCH) {
                int e = s_mini_gm_group_bases[i];
                if (g_mg_group_base != e) {
                    unsigned char ix = g_active_player_slot;
                    TouchSample* touch = &g_touch_info[ix];
                    if (touch->x <= MINIGM_TAB_TOUCH_W && touch->y >= lo && touch->y <= hi) {
                        g_mg_group_base = e;
                        m_group_base = e;
                        sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
                        load_group_icons();
                        m_scroll_delay = MINIGM_SCROLL_DELAY;
                    }
                }
            }
            return;
        }

        if (m_scroll_delay <= 0)
            return;
        if (v == 0)
            return;
        {
            int i;
            int lo;
            int hi;
            for (i = 0, lo = MINIGM_TAB_TOUCH_TOP, hi = MINIGM_TAB_TOUCH_BOTTOM; i < MINIGM_NUM_GROUPS;
                 i++, lo += MINIGM_TAB_PITCH, hi += MINIGM_TAB_PITCH) {
                int e = s_mini_gm_group_bases[i];
                if (m_group_base != e) {
                    unsigned char ix = g_active_player_slot;
                    TouchSample* touch = &g_touch_info[ix];
                    if (touch->x <= MINIGM_TAB_TOUCH_W && touch->y >= lo && touch->y <= hi) {
                        m_group_base = e;
                        sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
                        m_scroll_delay = MINIGM_SCROLL_DELAY;
                    }
                }
            }
        }
    }
}

void dScMiniGm_c::update_page_arrows()
{
    if (g_scene_fader->is_at_start() == 0)
        return;
    if (m_exiting != 0)
        return;
    if (m_page_flipped == 1)
        return;
    if (m_prev_page_timer > 0)
        return;
    if (m_next_page_timer > 0)
        return;
    if (m_exit_timer > 0)
        return;
    if (has_second_page() == 0)
        return;

    {
        int has = 0;
        u8 idx = g_active_player_slot;
        if (g_touch_info[idx].held) {
            if (g_touch_info[idx].edge)
                has = 1;
        }
        if (has == 0)
            return;
        if (g_mg_menu_page == 0) {
            u8 v = g_touch_info[idx].x;
            if (v < MINIGM_EXIT_X - MINIGM_EXIT_HALF)
                return;
            if (v > MINIGM_EXIT_X + MINIGM_EXIT_HALF)
                return;
            if (g_touch_info[idx].y < MINIGM_ARROW_TOUCH_Y0)
                return;
            if (g_touch_info[idx].y > MINIGM_ARROW_TOUCH_Y1)
                return;
            sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
            m_next_page_timer = MINIGM_PAGE_TURN_FRAMES;
            return;
        } else {
            u8 v = g_touch_info[idx].x;
            if (v < MINIGM_PREV_TOUCH_X0)
                return;
            if (v > MINIGM_PREV_TOUCH_X1)
                return;
            if (g_touch_info[idx].y < MINIGM_ARROW_TOUCH_Y0)
                return;
            if (g_touch_info[idx].y > MINIGM_ARROW_TOUCH_Y1)
                return;
            sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
            m_prev_page_timer = MINIGM_PAGE_TURN_FRAMES;
            return;
        }
    }
}

void dScMiniGm_c::update_game_select()
{
    int sel;
    int ok;
    int row;

    if (g_scene_fader->is_at_start() == 0)
        return;
    if (m_exiting != 0)
        return;
    if (m_page_flipped == 1)
        return;
    if (m_prev_page_timer > 0)
        return;
    if (m_next_page_timer > 0)
        return;
    if (m_exit_timer > 0)
        return;

    sel = -1;
    ok = 0;
    if (g_touch_info[g_active_player_slot].held != 0) {
        if (g_touch_info[g_active_player_slot].edge != 0)
            ok = 1;
    }
    if (ok != 0) {
        if (g_mg_menu_page == 0) {
            for (row = 0; row < MINIGM_GRID_ROWS; row++) {
                for (int col = 0; col < MINIGM_GRID_COLS; col++) {
                    if (g_touch_info[g_active_player_slot].x >= MINIGM_GRID_X + col * MINIGM_CELL_W
                        && g_touch_info[g_active_player_slot].x
                                < MINIGM_GRID_X + MINIGM_CELL_W + col * MINIGM_CELL_W
                        && g_touch_info[g_active_player_slot].y >= MINIGM_GRID_Y + row * MINIGM_CELL_H
                        && g_touch_info[g_active_player_slot].y
                                < MINIGM_GRID_Y + MINIGM_CELL_H + row * MINIGM_CELL_H)
                        sel = g_mg_group_base
                                + (row * MINIGM_GRID_COLS * MINIGM_ICON_STRIDE + col * MINIGM_ICON_STRIDE);
                }
            }
        } else {
            for (int col = 0; col < MINIGM_GRID_COLS; col++) {
                if (g_touch_info[g_active_player_slot].x >= MINIGM_ROW_X + col * MINIGM_CELL_W
                    && g_touch_info[g_active_player_slot].x
                            < MINIGM_ROW_X + MINIGM_CELL_W + col * MINIGM_CELL_W
                    && g_touch_info[g_active_player_slot].y >= MINIGM_ROW_Y
                    && g_touch_info[g_active_player_slot].y < MINIGM_ROW_Y + MINIGM_CELL_H)
                    sel = g_mg_group_base + (MINIGM_PAGE1_FIRST_GAME + col * MINIGM_ICON_STRIDE);
            }
        }
    }

    if (sel < 0)
        return;
    if (is_unlocked(sel) == 0)
        return;

    {
        const MinigameRow* src = &s_mini_gm_rows[sel];
        g_mg_last_selected[0] = sel;
        g_mg_menu_row.id = src->id;
        g_mg_menu_row.scene_param = src->scene_param;
        g_mg_menu_row.scoring_mode = src->scoring_mode;
        g_mg_menu_row.score_cap = src->score_cap;
        g_mg_menu_row.own_records = src->own_records;
        g_mg_menu_row.record_defaults = src->record_defaults;
        g_mg_menu_row.music_track = src->music_track;
        g_mg_menu_row.music_mode = src->music_mode;
        g_mg_menu_row.level = src->level;
    }
    load_icon_palette(sel);
    sound_play_bank2_2_d(NCS_SE_SYS_DECIDE);
    dScene_c::set_faders(&g_scene_wipe);
    g_scene_wipe.set_type(0);
    g_mg_menu_row.level = m_start_level;
    dScene_c::start_scene_fade(
            s_mini_gm_rows[g_mg_last_selected[0]].id, s_mini_gm_rows[g_mg_last_selected[0]].scene_param, 0
    );
    Audio::stop_loaded_music_layer1(MINIGM_MUSIC_FADE_FRAMES);
    m_exiting = 1;
    g_mini_gm_launched_game = 1;
}

void dScMiniGm_c::update_exit_button()
{
    if (g_scene_fader->is_at_start() == 0)
        return;
    if (m_exiting != 0)
        return;
    if (m_page_flipped == 1)
        return;
    if (m_prev_page_timer > 0)
        return;
    if (m_next_page_timer > 0)
        return;
    if (m_exit_timer > 0)
        return;
    unsigned int i = g_active_player_slot;
    bool ok = false;
    if (g_touch_info[i].held != 0) {
        if (g_touch_info[i].edge != 0)
            ok = true;
    }
    if (!ok)
        return;
    unsigned char x = g_touch_info[i].x;
    if (x < MINIGM_EXIT_X - MINIGM_EXIT_HALF)
        return;
    if (x > MINIGM_EXIT_X + MINIGM_EXIT_HALF)
        return;
    unsigned char y = g_touch_info[i].y;
    if (y < MINIGM_EXIT_Y - MINIGM_EXIT_HALF)
        return;
    if (y > MINIGM_EXIT_Y + MINIGM_EXIT_HALF)
        return;
    sound_play_bank2_2_d(NCS_SE_SYS_TITLE_RETBUTTON);
    m_exit_timer = MINIGM_EXIT_FRAMES;
}

void dScMiniGm_c::update_page_scroll()
{
    if (g_scene_fader->is_at_start() == 0)
        return;
    if (m_exiting != 0)
        return;
    if (m_prev_page_timer > 0)
        return;
    if (m_next_page_timer > 0)
        return;
    if (m_exit_timer > 0)
        return;
    if (g_mg_menu_page == 0) {
        if (m_sub_bg_scroll_x >= 0) {
            m_sub_bg_scroll_x -= MINIGM_BG_SCROLL_STEP;
            if (m_sub_bg_scroll_x <= 0) {
                m_sub_bg_scroll_x = 0;
                m_page_flipped = 0;
            }
        }
    } else {
        if (m_sub_bg_scroll_x <= DEG(0.967)) {
            m_sub_bg_scroll_x += MINIGM_BG_SCROLL_STEP;
            if (m_sub_bg_scroll_x >= DEG(0.967)) {
                m_sub_bg_scroll_x = DEG(0.967);
                m_page_flipped = 0;
            }
        }
    }
    g_sub_bg0_h_offset = (short)m_sub_bg_scroll_x;
    g_sub_bg3_h_offset = (short)m_sub_bg_scroll_x;
}

int dScMiniGm_c::has_second_page()
{
    int i, j;
    for (i = 0; i < MINIGM_NUM_GROUPS; i++) {
        for (j = MINIGM_PAGE1_FIRST_ROW; j < MINIGM_GAMES_PER_GROUP; j++) {
            if (is_unlocked(j * 4 + i))
                return 1;
        }
    }
    return 0;
}

int dScMiniGm_c::is_unlocked(int n)
{
    if (n < MINIGM_NUM_FREE_GAMES) {
        return 1;
    }
    return is_minigame_unlocked(n - MINIGM_NUM_FREE_GAMES);
}

int dScMiniGm_c::is_new(int n)
{
    if (n < MINIGM_NUM_FREE_GAMES) {
        return is_minigame_unseen(n + MINIGM_NUM_GAMES - MINIGM_NUM_FREE_GAMES);
    } else {
        return is_minigame_unseen(n - MINIGM_NUM_FREE_GAMES);
    }
}

void dScMiniGm_c::clear_new(int n)
{
    int seen = is_new(n);
    if (seen == 0)
        return;
    if (n < MINIGM_NUM_FREE_GAMES)
        mark_minigame_seen(n + MINIGM_NUM_GAMES - MINIGM_NUM_FREE_GAMES);
    else
        mark_minigame_seen(n - MINIGM_NUM_FREE_GAMES);
    g_mg_save_dirty = 1;
}

int dScMiniGm_c::get_save_table(int i)
{
    return ((u32)s_mini_gm_rows[i].scene_param >> 8) & MINIGM_SCENE_PARAM_MASK;
}

int dScMiniGm_c::get_record(int b, int c)
{
    int res = get_save_table(b);
    return get_minigame_record(res, c);
}

void dScMiniGm_c::set_record(int minigame, int first, int second)
{
    int first_value = first;
    int second_value = second;
    int table = get_save_table(minigame);
    set_minigame_record(table, first_value, second_value);
}

void dScMiniGm_c::save_if_dirty()
{
    if (g_mg_save_dirty != 1)
        return;
    if (g_scene_fader->is_at_start() == 0)
        return;
    SaveImage::save_minigames(&g_minigame_save);
    g_mg_save_dirty = 0;
    g_soft_reset_disabled = 0;
}
