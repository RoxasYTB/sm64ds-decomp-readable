enum DScStageCAssetId {
    ASSET_D_2D_UPR_COURSE_CLEAR_MESSAGE_NCL_BIN = 0x025a
};

#include "game/cutscene/cutscene_script.h"
#include "game/game_mode.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "game/stage/area_ids.h"
#include "base_types.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/input/controller_state.h"
#include "engine/link/wireless_settings.h"
#include "engine/display/fader_brightness.h"
#include "engine/display/fader_color.h"
#include "game/stage/stage_scene.h"
#include "game/stage/course_overlay.h"
#include "game/stage/course_timer.h"
#include "game/game_decls.h"
#include "engine/file/file_load.h"
#include "audio/sound_player.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/player/player_actor.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"
#include "game/scene/scene_base.h"
#include "game/stage/stage_events.h"
#include "engine/model/model_simple.h"
#include "game/camera/camera.h"
#include "engine/particle/particle_effects.h"
#include "engine/render/distance_fog.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/display/fader_wipe.h"
#include "engine/save/save_file.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/model/model_texture_srt.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox.h"
#include "engine/render/sprite_oam.h"
#include "menu/message/message_screen.h"
#include "engine/heap/memory_api.h"
#include "engine/heap/heap_core.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "msl/msl_core.h"
#include "game/actors/trigger/endless_stairs_music.h"
#include "engine/math/matrix_2d.h"
#include "engine/math/calc.h"
#include "engine/render/graphics_callback.h"
#include "engine/collision/view_culling.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "msl/msl_string.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
#include "menu/hud/power_meter_ids.h"
#include "nitro/pad/pad_key_masks.h"
#include "engine/link/wireless_session.h"
#include "engine/file/archive_ids.h"

#define STAGE_SOUND_GROUP_VS_MAIN      0x2B
#define STAGE_SOUND_GROUP_VS_CROSS     0x2C
#define STAGE_SOUND_GROUP_VS_ISLAND    0x2D
#define STAGE_SOUND_GROUP_PEACH_SLIDER 0x2E

#define PAUSE_STATE_CASTLE_INIT    0x00
#define PAUSE_STATE_CASTLE         0x01
#define PAUSE_STATE_COURSE_INIT    0x02
#define PAUSE_STATE_COURSE         0x03
#define PAUSE_STATE_VS_INIT        0x04
#define PAUSE_STATE_VS             0x05
#define PAUSE_STATE_VS_QUIT        0x06
#define PAUSE_STATE_CONTROLS_INIT  0x07
#define PAUSE_STATE_CONTROLS       0x08
#define PAUSE_STATE_OPTIONS_INIT   0x09
#define PAUSE_STATE_OPTIONS        0x0a
#define PAUSE_STATE_NO_MENU        0x0b
#define PAUSE_STATE_QUIT_INIT      0x0c
#define PAUSE_STATE_QUIT           0x0d
#define PAUSE_STATE_SAVE_INIT      0x0e
#define PAUSE_STATE_SAVING         0x0f
#define PAUSE_STATE_DONT_SAVE_INIT 0x10
#define PAUSE_STATE_DONT_SAVE      0x11
#define PAUSE_STATE_DONT_SAVE_DONE 0x12
#define PAUSE_STATE_EXIT_COURSE    0x13

#define GAME_PAUSE_NONE    0
#define GAME_PAUSE_OPEN    1
#define GAME_PAUSE_CLOSING 2

#define LC_STEP_INIT        0
#define LC_STEP_COUNT_COINS 1
#define LC_STEP_MENU_INIT   2
#define LC_STEP_MENU        3
#define LC_STEP_SAVE_INIT   4
#define LC_STEP_SAVING      5
#define LC_STEP_CLOSE       6
#define LC_COINS_DONE_WAIT_FRAMES 30
#define LC_MENU_WAIT_FRAMES       60

#define VS_EXIT_STEP_MENU 0
#define VS_EXIT_STEP_FADE 1
#define VS_EXIT_STEP_DONE 2

#define LC_BUTTON_SAVE_CONTINUE     0
#define LC_BUTTON_SAVE_QUIT         1
#define LC_BUTTON_NO_SAVE           2
#define PAUSE_BUTTON_CONTINUE       0
#define PAUSE_BUTTON_CONTROLS       1
#define PAUSE_BUTTON_OPTIONS        2
#define PAUSE_BUTTON_QUIT           3
#define PAUSE_BUTTON_EXIT_COURSE    3
#define VS_PAUSE_BUTTON_CONTINUE    0
#define VS_PAUSE_BUTTON_EXIT_COURSE 1
#define VS_PAUSE_BUTTON_QUIT        2
#define QUIT_BUTTON_CONTINUE        0
#define QUIT_BUTTON_SAVE            1
#define QUIT_BUTTON_DONT_SAVE       2
#define DONT_SAVE_BUTTON_QUIT       0
#define DONT_SAVE_BUTTON_BACK       1
#define CONTROLS_ROW_OK_BACK        3
#define OPTIONS_ROW_SOUND           0
#define OPTIONS_ROW_BACKLIGHT       1
#define OPTIONS_ROW_OK_BACK         2

#define CONTROLS_PLTT_SHIFT         0x4000
#define OPTIONS_PLTT_ROW_NORMAL     0x3000
#define OPTIONS_PLTT_ROW_HIGHLIGHT  0x4000
#define OPTIONS_PLTT_BOX_NORMAL     0x5000
#define OPTIONS_PLTT_BOX_HIGHLIGHT  0x6000
#define OPTIONS_SOUND_BOX_TILE_OFFSET 0xae

#define PAUSE_PAGE_TOTAL            0xf
#define PAUSE_NUM_PAGES             0x10
#define NUM_STARS_PER_COURSE        7
#define COINS_PER_LIFE              50
#define CIRCLE_WIPE_FRAMES          30
#define ZOOM_BUTTON_ACTIVE_FRAMES   16
#define MUSIC_QUIT_FADE_FRAMES      10

#define PAUSE_INPUT_LOCKOUT_FRAMES 0xf

#define CAMERA_TOUCH_NONE   0
#define CAMERA_TOUCH_ARROWS 1
#define CAMERA_TOUCH_ZOOM   2

#define MENU_BUTTON_X        8
#define MENU_BUTTON_WIDTH    240
#define MENU_BUTTON_HEIGHT   32
#define MENU_BUTTON_PITCH    40
#define MENU_TOP_CASTLE_PAGE 32
#define MENU_TOP_COURSE_PAGE 24
#define MENU_TOP_3_BUTTONS   40
#define MENU_ROW_Y(top, n)     ((top) + (n) * MENU_BUTTON_PITCH)
#define BG_TILE_OFFSET(y)      ((y) / 8 * 32)
#define MENU_ROW_TILES(top, n) BG_TILE_OFFSET(MENU_ROW_Y(top, n))
#define VS_EXIT_RETRY_Y      56
#define VS_EXIT_QUIT_Y       104
#define MENU_OK_BACK_Y       152
#define MENU_BACK_BUTTON_X   216
#define DONT_SAVE_QUIT_X     0x28
#define DONT_SAVE_BACK_X     0x88
#define DONT_SAVE_BUTTON_WIDTH 0x50

#define STAGE_SCREEN_CENTER_X 128
#define SCREEN_MAX_X          255
#define SCREEN_MAX_Y          191

#define BOUNCING_ARROW_Y_UP         0xae
#define BOUNCING_ARROW_Y_DOWN       0xb0
#define BOUNCING_ARROW_TOGGLE_SLOW  0x10
#define BOUNCING_ARROW_TOGGLE_FAST  8
#define BOUNCING_ARROW_X_LEFT       64
#define BOUNCING_ARROW_X_RIGHT      192
#define BOUNCING_ARROW_X_EDGE_LEFT  12
#define BOUNCING_ARROW_X_EDGE_RIGHT 244

#define LC_PALETTE_CYCLE_FRAMES            12
#define LC_PALETTE_STEP_SHIFT              2
#define LC_MESSAGE_PLTT_OFFSET             0x1c0
#define LC_MESSAGE_PLTT_SIZE               0x10
#define LC_CONGRATULATIONS_Y               56
#define LC_HIGH_SCORE_BELOW_CONGRATS_Y     112
#define LC_HIGH_SCORE_Y                    128
#define LC_COIN_COUNTER_Y                  128
#define LC_COIN_COUNTER_Y_BELOW_CONGRATS   112
#define LC_NEW_RECORD_SHIFT_Y              16
#define LC_COIN_ICON_X                     104
#define LC_COIN_TIMES_X                    120
#define LC_COIN_TIMES_DY                   8
#define LC_COIN_NUMBER_X                   128
#define LC_NUM_BUTTONS                     3
#define VS_EXIT_NUM_BUTTONS                2
#define PAUSE_NUM_BUTTONS                  4
#define VS_PAUSE_NUM_BUTTONS               3
#define CONTROLS_NUM_MODE_ROWS             3
#define QUIT_NUM_BUTTONS                   3
#define OPTIONS_NUM_ROWS                   2

#define PAUSE_ARROW_PREV_PAGE        1
#define PAUSE_ARROW_NEXT_PAGE        2
#define OPTIONS_ARROW_RIGHT          1
#define OPTIONS_ARROW_LEFT           2
#define PAUSE_ARROW_PRESS_FRAMES     3
#define PAUSE_PAGE_UNDERFLOW         0xFF
#define PAUSE_ARROW_ZONE_WIDTH       56
#define PAUSE_ARROW_ZONE_HEIGHT      32
#define PAUSE_ARROW_RIGHT_ZONE_X     200
#define PAUSE_ARROW_LEFT_X           20
#define PAUSE_ARROW_LEFT_X_PRESSED   18
#define PAUSE_ARROW_RIGHT_X          236
#define PAUSE_ARROW_RIGHT_X_PRESSED  238
#define PAUSE_ARROW_Y                96
#define PAUSE_ARROW_SUB_Y            16
#define STAR_ROW_X                   80
#define STAR_ROW_Y                   96
#define STAR_ROW_STEP                16
#define RENDER_NUMBER_MAX_DIGITS     3
#define RENDER_NUMBER_DIGIT_WIDTH    9

#define CONTROLS_BG2_MAP_BASE        0xd
#define CONTROLS_BG2CNT_KEEP_MASK    0x43
#define CONTROLS_BG2CNT_CHAR_BASE    0x10
#define CONTROLS_ROW_Y(n)            (30 + (n) * MENU_BUTTON_PITCH)
#define CONTROLS_ROW_BUTTON_Y(n)     (32 + (n) * MENU_BUTTON_PITCH)
#define CONTROLS_ROW_HIT_HEIGHT      36
#define CONTROLS_LAST_BUTTON(mode)   ((mode) + 1)
#define CONTROLS_OK_X                0x4c
#define CONTROLS_OK_WIDTH            0x54
#define CONTROLS_OK_X_ES             0x44
#define CONTROLS_OK_WIDTH_ES         0x64
#define CONTROLS_OK_X_DE             0x3c
#define CONTROLS_OK_WIDTH_DE         0x74
#define OPTIONS_OK_X                 0x50
#define OPTIONS_OK_WIDTH             0x50
#define OPTIONS_OK_X_ES              0x40
#define OPTIONS_OK_WIDTH_ES          0x70
#define OPTIONS_OK_X_DE              0x48
#define OPTIONS_OK_WIDTH_DE          0x60
#define OPTIONS_LAST_SOUND_LEFT      1
#define OPTIONS_LAST_SOUND_RIGHT     2
#define OPTIONS_LAST_BACKLIGHT_ON    3
#define OPTIONS_LAST_BACKLIGHT_OFF   4
#define OPTIONS_LAST_BACKLIGHT_FLIP  5
#define OPTIONS_SOUND_BOX_FLASH_FRAMES 8

#define VS_NEW_STAR_BLINK_PERIOD     60
#define VS_NEW_STAR_BLINK_OFF_FRAMES 10
#define VS_BANNER_Y                  48
#define VS_COUNTDOWN_Y               80

#define NUM_LEVEL_RETURN_ENTRIES       8
#define NUM_DEATH_TABLE_LEVEL_PARTS    3
#define DEATH_TABLE_WORDS              16
#define DEATH_TABLE_BIT_MASK           0x1f
#define MAX_SPIKE_BOMBS                8
#define NUM_MAP_CAP_ICONS              9
#define MAX_STAR_MARKERS               12
#define NUM_STAGE_COMMON_MODEL_FILES   12
#define NUM_STAGE_WIPES                7
#define NUM_ACTOR_BANK_OVERLAYS        7
#define NUM_VS_STAR_SPAWN_ORDERS       6
#define NUM_PAD_BUTTON_BITS            16
#define STAGE_SOUND_ENTRIES_PER_LEVEL  3
#define STAGE_SOUND_BANK_DEFAULT       0x36
#define STAR_ID_VS_SOUND_GROUP         2
#define STAGE_BG0_PRIORITY             2
#define STAGE_BG2_PRIORITY             2
#define STAGE_START_FRAME_STEP         2
#define BG_SCREEN_MAP_SIZE             0x800
#define BG_SCREEN_MAP_OFFSET(n)        ((n) * BG_SCREEN_MAP_SIZE)
#define BG_SCREEN_ROW_BYTES            0x40
#define BG1_MAP_SELECT                 BG_SCREEN_MAP_OFFSET(1)
#define BG1_MAP_SAVE                   BG_SCREEN_MAP_OFFSET(2)
#define BG1_MAP_PLAY_MODE              BG_SCREEN_MAP_OFFSET(3)
#define BG1_MAP_OPTION                 BG_SCREEN_MAP_OFFSET(4)
#define BG1_MAP_GAMEOVER_NO_SAVE       BG_SCREEN_MAP_OFFSET(5)
#define BG2_MAP_TOUCH_AREA_MODEC       BG_SCREEN_MAP_OFFSET(2)
#define BG2_MAP_PAGE_OR_TOUCH_TO_SELECT BG_SCREEN_MAP_OFFSET(3)
#define BG2_MAP_TOUCH_TO_SELECT_CASTLE BG_SCREEN_MAP_OFFSET(5)
#define BG_SCR_ROW_1                   BG_SCR_WIDTH_TILES
#define BG_SCR_ROW_2                   (BG_SCR_WIDTH_TILES * 2)
#define BG_SCR_ROW_3                   (BG_SCR_WIDTH_TILES * 3)
#define MENU_BACKGROUND_DIM            7
#define PAUSE_LABEL_Y                  96
#define NUM_OK_BACK_BUTTONS            2
#define SAVE_MENU_NUM_BUTTONS          2
#define SAVE_MENU_BUTTON_TILES         10
#define OPTIONS_SOUND_BOX_TILES        15
#define OPTIONS_ROW_TILES              10
#define OPTIONS_NUM_BACKLIGHT_BUTTONS  2
#define OPTIONS_BACKLIGHT_BUTTON_TILES 7
#define OPTIONS_BACKLIGHT_BUTTON_WIDTH 0x38
#define OPTIONS_BACKLIGHT_FLIP_WIDTH   0x48
#define RAINBOW_MARIO_RETURN_ENTRANCE  0xa
#define CASTLE_FALLBACK_ENTRANCE       0xd
#define STAGE_SOUND_GROUP_BOB_STARS_1_4 4
#define STAGE_SOUND_GROUP_BOB_STAR_2    5
#define CLEAR_SCREEN_FILL_TILE         0x10d0
#define PLAYER_TRG_SEQS_DEFAULT        2
#define PLAYER_TRG_SEQS_VS             5
#define PLAYER_SEQS_VS                 3
#define STAR_CAMERA_SETTINGS_ALL_DEFAULT 0x44444444
#define STAR_CAMERA_SETTING_BITS       4
#define STAR_CAMERA_SETTING_MASK       0xf
#define WATER_HEIGHT_NONE              0x80000000
#define GX_ALL_DISPLAY_LAYERS          0x1f
#define SAVE_FLAG2_CASTLE_MUSIC        0x200
#define TERESA_HOUSE_MAIN_ENTRANCE     4
#define PLAYROOM_REC_ROOM_ENTRANCE     4
#define CANNON_WIPE_START_INTERP       0xc00
#define MINIMAP_ID_UNSET_RAW           0xf
#define LEVEL_INFO_SKYBOX_WORD         6
#define LEVEL_INFO_SKYBOX_SHIFT        4
#define LEVEL_INFO_SKYBOX_MASK         0x1f
#define SKYBOX_POLYGON_ID              2

#define BMD_MATERIAL_POLYGON_ID_MASK    0x1f0000
#define BMD_MATERIAL_FLAG_HIDDEN        0x80000000
#define BMD_MATERIAL_ALPHA_FOG_MASK     0x3f000000
#define BMD_MATERIAL_ALPHA_FOG_DEFAULT  0x13000000

#define FOG_NUM_DENSITIES                32
#define FOG_DENSITY_MAX                  0x7f
#define FOG_COLOR_ALPHA                  31
#define FOG_DEFAULT_SHIFT                6
#define FOG_DEFAULT_UNDERWATER_DENSITY   0x28
#define FOG_NORMAL_DENSITY_STEP          4
#define FOG_UNDERWATER_DENSITY_STEP      2

#define TOUCH_DELAY_FRAMES           5
#define TOUCH_STICK_RADIUS           0x24
#define TOUCH_STICK_RADIUS_DUAL_HAND 0x30
#define TOUCH_STICK_DEAD_ZONE        4

#define MSG_VS_CONNECTION_ERROR 0x13
#define MSG_VS_EXIT             0x1f

#define SAVE_STATUS_FRAMES 120

#define VS_COUNTDOWN_START         3
#define VS_COUNTDOWN_STEP_FRAMES   40
#define VS_NEW_STAR_BANNER_FRAMES  180

#define NUM_PLAYERS_MAX    4
#define START_NUM_LIVES    4
#define PLAYER_HEALTH_FULL 0x880
#define MAX_NUM_LIVES      0x64
#define MAX_NUM_RED_COINS  0x63
#define MAX_NUM_COINS      255

enum StageFileId {
    FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN = 0x9801,
    FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN = 0x9803,
    FILE_D_2D_FRAMEWORK_SELECT_NSC_BIN = 0x9804,
    FILE_D_2D_TOUCH_AREA_MODEAB_NSC_BIN = 0x9805,
    FILE_D_2D_TOUCH_AREA_MODEC_NSC_BIN = 0x9806,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN = 0x9808,
    FILE_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN = 0x9809,
    FILE_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN = 0x980a,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN = 0x980b,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa001,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa009,
    FILE_D_2D_FRAMEWORK_OPTION_E_NSC_BIN = 0xa00b,
    FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN = 0xa00d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN = 0xa00f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa401,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa409,
    FILE_D_2D_FRAMEWORK_OPTION_F_NSC_BIN = 0xa40b,
    FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN = 0xa40d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN = 0xa40f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa801,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa809,
    FILE_D_2D_FRAMEWORK_OPTION_G_NSC_BIN = 0xa80b,
    FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN = 0xa80d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN = 0xa80f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac01,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac09,
    FILE_D_2D_FRAMEWORK_OPTION_I_NSC_BIN = 0xac0b,
    FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN = 0xac0d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN = 0xac0f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb001,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb009,
    FILE_D_2D_FRAMEWORK_OPTION_S_NSC_BIN = 0xb00b,
    FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN = 0xb00d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN = 0xb00f,
};

struct OamEntry;

dScStage_c::graphCallback_c s_stage_graph_callback;
dClipper g_clipper;

extern "C" int is_button_input_valid(void);
extern "C" int sublevel_to_level(int lv);
extern "C" int get_owner_language(void);
extern "C" void give_lives(int delta);
extern "C" void deallocate(void* ptr);
int can_local_player_pause(void);
void set_controller_mode(unsigned char mode);
int is_star_collected(int lv, int star);
extern "C" {
void set_bg2_offset(int x, int y);
void set_bg3_offset(int x, int y);
void set_bg1_offset(int x, int y);
void set_sub_bg0_offset(int x, int y);
void set_sub_bg1_offset(int x, int y);
void* load_file(int handle);
unsigned int load_compressed_file_at(int id, void* dst);
int get_sound_mode(void);
void set_sound_mode(int mode);
void turn_backlight_on(void);
void turn_backlight_off(void);

extern int g_frame_step;
extern u8 g_backlight_enabled;
extern u8 g_options_hidden_setting;
extern s16 g_player_health[];

extern unsigned int g_next_actor_update_mask;
extern unsigned int g_actor_update_mask;
extern const u8 s_decimal_divisors[];

extern volatile int s_ok_back_button_tile_widths[];
extern u16 s_ok_back_button_tile_offsets[];
extern u16 s_options_menu_button_tile_offsets[];
extern u16 s_backlight_button_tile_offsets[];
extern s16 s_course_name_message_ids[];
extern u8 g_msg_box_open;

extern u8 g_main_screen_layers;

extern u8 g_sub_screen_layers;
extern CourseTimer g_race_timer;
extern int g_session_state;
extern int g_global_timer;
extern u8 g_vs_exiting_course;
extern u8 g_meter_counter_slide_state;
extern u8 g_zoom_button_active_timer;
extern OamEntry* g_controller_mode_texts_es[];
extern OamEntry* g_controller_mode_texts_it[];
extern OamEntry* g_controller_mode_texts_de[];
extern OamEntry* g_controller_mode_texts_fr[];
}

struct MinimapDesc {
    u32 w[4];
};
struct LevelReturnEntry {
    s8 level;
    s8 return_level;
    u8 entrance;
};
struct OvTbl {
    unsigned int t[7];
};

struct LevelTexAnim {
    int x;
    BTAFile* bta;
    s8 minimap_id;
    char pad[3];
};
struct LevelInfo {
    char pad[8];
    u16 model_file;
    char pad_0a[2];
    u16 minimap_tiles_file;
    u16 minimap_palette_file;
    LevelTexAnim* entries;
    unsigned char count;
    u8 camera_flags;
    s16 minimap_scale;
};

extern "C" {
extern int OVERLAY_60_ID;
extern int OVERLAY_98_ID;
extern int OVERLAY_102_ID;
extern const char g_vs_star_spawn_orders[][0xC];
extern const u8 s_character_exit_wipes[];
extern u16 s_wipe_file_ids[7];
extern u16 s_castle2_f_wipe_file_ids[7];
extern u16 s_vs_wipe_file_ids[7];
extern u16 s_skybox_file_ids[];
extern struct LevelReturnEntry s_level_return_table[];
extern s16 s_d_pad_angles[];
extern SharedFileRef* const s_stage_common_model_files[NUM_STAGE_COMMON_MODEL_FILES];
extern const unsigned char s_stage_sound_groups[];
extern u8 s_stage_sound_banks[];
extern s8 s_stage_music_ids[];
extern const OvTbl s_actor_bank_overlay_ids[];
extern const int s_level_overlay_ids[];
extern const unsigned char s_level_actor_banks[][7];
extern u8 g_match_player_count;

s8 g_next_sublevel = -1;
u8 g_star_select_picked_character = 0xff;
s8 g_checkpoint_sublevel = -1;
s8 g_return_sublevel = -1;
s8 g_current_area_id = -1;
s8 g_last_course_sublevel = SUBLEVEL_BOMBHEI_MAP;
u8 g_player_characters[4] = { 0, 1, 2, 3 };
int g_level_max_y = 0x7fffffff;
int s_loaded_level_overlay = -1;
unsigned int g_star_camera_settings = STAR_CAMERA_SETTINGS_ALL_DEFAULT;
int g_level_min_y = (int)0x80000000;
extern u16* g_button_maps_by_control_mode[];
extern LevelInfo* g_level_info_table[];
extern s32 g_stage_resources_ready;

extern dGraph_c::callback_c* g_graph_callback;

static u8 s_next_pause_state;
u8 g_next_star_id;

static u8 s_vs_new_star_sound_played;
u8 g_num_view_objs;
static u8 s_selected_hidden_setting;
u8 g_return_entrance_id;
u8 g_game_over_screen_active;

u8 g_num_vs_stars_collected;
u8 g_level_clear_screen_active;

static u8 s_pause_arrow_press_timer;
static u8 s_num_entrance_objs;
static u8 s_paused_with_select;

u8 g_num_players;
u8 g_current_star_id;
u8 g_last_collected_star_id;
u8 g_collected_star_id;
static u8 s_menu_wait_timer;
static u8 s_pause_unused_flag;

static u8 s_selected_sound_mode;

static u8 s_pressed_pause_arrow;

static u8 s_options_repaint_timer;

static u8 s_ok_back_row_pressed;

static u8 s_menu_highlight_delay;
static u8 s_pause_state;
static u8 s_checkpoint_entrance_id;

u8 g_local_player_id;
u8 g_carried_yoshi_egg_params;
static u8 s_num_fog_objs;
static u8 s_num_minimap_scale_objs;
static u8 s_level_clear_coin_count;
u8 g_current_entrance_id;
static u8 s_next_entrance_id;
static u8 s_return_state;
static u8 s_checkpoint_star_id;
u8 g_in_cannon_view;
static u8 s_level_overlays_preloaded;
static u8 s_buzzer_sound_just_played;
static u8 s_stop_music_during_fade;

u8 g_show_touch_screen_arrows;
u8 g_show_red_coin_markers;
u8 g_camera_zoom_unused_flag;
static u8 s_vs_exit_screen_step;

u8 g_vs_exit_screen_active;

static u8 s_return_to_rec_room;

static u8 s_back_button_selected;

static u8 s_paused_during_timer;

static u8 s_last_small_button;
static u8 s_level_clear_palette_timer;
u8 g_new_star_collected;
static u8 s_level_clear_new_record;

static u8 s_num_menu_buttons;

static u8 s_save_menu_timer;
u8 g_vs_countdown_number;
u8 g_level_entry_band;

u8 g_game_paused;

static u8 s_pause_displayed_course;

static u8 s_backlight_flash_timer;
static u8 s_num_teleport_dest_objs;
u8 g_level_clear_step;

u8 g_game_mode;

static u8 s_selected_controller_mode;

static u8 s_selected_menu_button;

static u8 s_sound_box_flash_timer;
u8 g_num_minimap_tile_objs;

static u8 s_selected_backlight_button;

static u8 s_course_arrows_hidden;

s8 g_num_lives;
s8 g_current_sublevel;
u8 g_prev_return_state;

static u16 s_pause_input_lockout;

static u16 s_vs_countdown_timer;

static u16 s_vs_new_star_timer;
s8 g_num_red_coins[4];

extern s8 g_num_red_coins_of_player1;

s8 g_num_stage_stars[4];
extern s8 g_num_stage_stars_of_player1;
static StageAreaInfo* s_stage_areas;

dCamera_c* g_camera;
struct FogEntry {
    u8 enabled;
    u8 red;
    u8 fog_green;
    u8 fog_blue;
    u16 fog_near;
    u16 fog_far;
};

static char* s_fog_objs;

static int s_level_model_data;
static dFdWipe_c* s_wipes;
static LVLOverlay::CourseObject* s_entrance_objs;
s32 g_water_height;
static void* s_teleport_dest_objs;
u16* g_minimap_tile_objs;
void* g_unused_type13_objs;

dActor_c* g_castle_key_rabbit;
static LevelInfo* s_level_info;

u8* g_vs_star_spawn_order;
static short* s_minimap_scale_objs;
static s32 s_event_flags;

u8 g_camera_press_state[4];
static void* s_view_objs;
short g_num_coins[4];

static u16 s_menu_button_tile_offsets[4];

static u16 s_camera_touch_masks[4];

u8 g_map_cap_icon_characters[9];

u8 g_star_marker_types[12];
daPly_c* g_players[4];

dActor_c* g_spike_bombs[8];

int g_map_cap_icon_owners[9];

dActor_c* g_star_markers[12];

PadInputState g_controller_inputs[4];

static u32 s_actor_death_table[3][16];
extern dFdBrightness_c* g_scene_fader;
extern dFdColor_c g_scene_color_fader;
extern int g_running_kuppa_script;

static inline int IsVsMode()
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

static inline int is_castle_fall_cutscene_running()
{
    return g_game_mode == GAME_MODE_CASTLE_FALL;
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

static inline int is_level_entry_done(daPly_c* player)
{
    return player->m_level_entry_done != 0;
}

static inline int is_touch_just_begun(int slot)
{
    return g_touch_info[slot].held != 0 && g_touch_info[slot].edge != 0;
}

extern u8 g_vs_msg_state;
extern PadSample g_pad_data[];
extern u16 g_pad_data_pressed[];
extern u16 g_vs_timer_tick_timer;
}

struct ObjTeleport;
int is_actor_on_current_minimap(int actor);
void update_minimap(MinimapDesc* desc, u32 a, u32 b, u32 c, u32 d);
void start_entrance_fader_wipe(int index);
void start_exit_character_wipe(void);
void close_circle_wipe(void);
void start_cannon_view_wipe(void);
void enter_big_boos_haunt(void);
void hit_death_plane(int return_state);
void exit_level(void);
void set_next_level(int return_state);
void set_next_star(void);
void death_table_set_bit(s32 id);
u32 death_table_get_bit(s32 id);
void give_vs_stars(int idx, int delta);
void clear_spike_bomb(int idx);
void set_star_marker(int i, dActor_c* actor, int marker_type);
void collect_star_in_cur_level(s32 star_id);
s32 is_star_collected_in_cur_level(s32 star_id);
signed char num_red_coins(void);
int give_red_coins(int i, int amt);
short num_coins(void);
void give_coins(int idx, int amount);
void init_controller_mode(int idx, u8 val_value);
int claim_map_cap_icon_slot(int owner, unsigned char character);
int get_level_minimap_scale(void);
int get_minimap_palette_file(void);
int get_minimap_tiles_file(void);
void hide_area(int idx);
void show_area(int idx);
unsigned char is_area_showing(int idx);
void load_level(int level_id, u32 entrance_id, int star_id, u32 load_mode, s8 return_entrance_id);
void start_minigame_menu(u8 return_to_rec_room);
void prepare_vs_mode(void);
int start_with_far_camera(void);
unsigned char get_star_camera_setting(int idx);
int get_minimap_scale(int idx);
void set_minimap_scale_objs(short* table, int count);
int get_minimap_id(dActor_c* actor, int arg);
void set_minimap_tile_objs(u16* table, int count);
void set_fog_objs(char* table, int count);
struct ObjTeleport* get_teleport_dest_obj(int i);
void set_teleport_dest_objs(void* table, int count);
void set_view_objs(void* table, int count);
void set_touch_screen_delay(void);
void reset_input(void);
int is_level_tiny_huge_island_outside(int sublevel);
int is_level_inside_castle(int sublevel);
int get_sound_group_id(int group, int sub);
void preload_level_overlays(int level_id);
s8 get_level_part(s32 level);
void open_cannon_in_level(s8 level_id);
int is_cannon_open_in_level(s8 level_id);
void collect_star_in_level(s8 level_id, s32 star_id);
int is_star_collected_in_level(s8 level_id, s32 star_id);
void spawn_hundred_coin_star(char* raw);
void unload_level_overlays(int level_id);
void load_level_overlays(int level);
void load_or_unload_object_overlays(void (*fn)(int), int level_id);

namespace ParticleFx {
void render_all();
}

namespace Audio {
void reset_player_voice_group();
void load_group_and_set_bank(int group, int bank);
void set_music(u32 player, u32 music);
}

#pragma defer_codegen off

dScStage_c::~dScStage_c()
{ }

void dScStage_c::ve_update()
{
    u8 t = s_menu_highlight_delay;
    u8 t2;
    u8 s;
    if (t != 0) {
        s_menu_highlight_delay = t - g_frame_step;
        if (s_menu_highlight_delay == 0) {
            dScStage_c::update_menu_buttons(0);
        }
    }
    t2 = s_menu_wait_timer;
    if (t2 != 0) {
        s_menu_wait_timer = t2 - g_frame_step;
        return;
    }
    s = s_vs_exit_screen_step;
    switch (s) {
        case VS_EXIT_STEP_MENU: {
            int ok = 0;
            u8 idx2;
            u8 a;
            if (g_touch_info[g_active_player_slot].held) {
                if (g_touch_info[g_active_player_slot].edge)
                    ok = 1;
            }
            if (ok == 0) {
                if (is_button_input_valid() == 0)
                    return;
            }
            idx2 = g_active_player_slot;
            a = g_touch_info[idx2].x;
            if (((u8)(a - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                 && (u8)(g_touch_info[idx2].y - VS_EXIT_RETRY_Y) < MENU_BUTTON_HEIGHT)
                || is_button_input_valid() != 0) {
                if (s_selected_menu_button == 0) {
                    s_menu_highlight_delay = g_frame_step << 2;
                }
                s_selected_menu_button = 0;
                s_menu_wait_timer = g_frame_step << 3;
                dScStage_c::update_menu_buttons(0);
                s_vs_exit_screen_step = VS_EXIT_STEP_FADE;
                g_vs_exiting_course = 1;
                sound_play_bank2_2_d(NCS_SE_SYS_GAMEOVER_RETRY);
                if ((u8)(g_touch_info[g_active_player_slot].x - 40) < 176)
                    return;
                return;
            } else {
                u8 idx3 = g_active_player_slot;
                if ((u8)(g_touch_info[idx3].x - MENU_BUTTON_X) >= MENU_BUTTON_WIDTH)
                    return;
                if ((u8)(g_touch_info[idx3].y - VS_EXIT_QUIT_Y) >= MENU_BUTTON_HEIGHT)
                    return;
                if (s_selected_menu_button == 1) {
                    s_menu_highlight_delay = g_frame_step << 2;
                }
                s_selected_menu_button = 1;
                dScStage_c::update_menu_buttons(0);
                s_menu_wait_timer = g_frame_step << 3;
                s_vs_exit_screen_step = VS_EXIT_STEP_FADE;
                g_vs_exiting_course = 1;
                sound_play_bank2_2_d(NCS_SE_SYS_GAMEOVER_QUIT);
                if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        case VS_EXIT_STEP_FADE: {
            if (s_selected_menu_button == 0) {
                dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_FROM_COURSE, FADE_COLOR_BLACK);
            } else {
                dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
            }
            s_vs_exit_screen_step = VS_EXIT_STEP_DONE;
            g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
            g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
            G2_BlendNone();
            G2S_BlendNone();
            break;
        }
    }
}
void dScStage_c::ve_init()
{
    unsigned int a;
    unsigned int b;

    a = g_main_screen_layers ^ DISPLAY_LAYER_OBJ;
    b = g_sub_screen_layers ^ DISPLAY_LAYER_OBJ;
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8800,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000, GX_BG_CHARBASE_0x10000
    );
    DialogMessage::display_vs_exit_text(MSG_VS_EXIT);
    s_menu_button_tile_offsets[0] = BG_TILE_OFFSET(VS_EXIT_RETRY_Y);
    s_menu_button_tile_offsets[1] = BG_TILE_OFFSET(VS_EXIT_QUIT_Y);
    s_num_menu_buttons = VS_EXIT_NUM_BUTTONS;
    s_selected_menu_button = 0;
    dScStage_c::update_menu_buttons(true);
    set_bg2_offset(0, 0);
    set_sub_bg0_offset(0, 0);
    set_sub_bg1_offset(0, 0);
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
    g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
    g_actor_update_mask = g_next_actor_update_mask;
    g_vs_exit_screen_active = 1;
    s_vs_exit_screen_step = VS_EXIT_STEP_MENU;
    G2_SetBlendBrightness(a | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
    G2S_SetBlendBrightness(b | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
}

void dScStage_c::render_bouncing_arrows()
{
    int arrow_y;
    unsigned char paused;
    if (g_frame_step == 1) {
        arrow_y = (g_global_timer & BOUNCING_ARROW_TOGGLE_SLOW) ? BOUNCING_ARROW_Y_UP : BOUNCING_ARROW_Y_DOWN;
    } else {
        arrow_y = (g_global_timer & BOUNCING_ARROW_TOGGLE_FAST) ? BOUNCING_ARROW_Y_UP : BOUNCING_ARROW_Y_DOWN;
    }
    paused = g_game_paused;
    if ((paused == 0 && g_show_touch_screen_arrows != 0 && !IsVsMode())
        || (paused != 0
            && (unsigned char)(s_pause_state + (u8)-PAUSE_STATE_OPTIONS_INIT)
                    <= (unsigned)(PAUSE_STATE_NO_MENU - PAUSE_STATE_OPTIONS_INIT))) {
        g_oam::render(
                0, g_oam::g_bouncing_arrow, BOUNCING_ARROW_X_LEFT, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
        );
        g_oam::render(
                0, g_oam::g_bouncing_arrow, STAGE_SCREEN_CENTER_X, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
        );
        g_oam::render(
                0, g_oam::g_bouncing_arrow, BOUNCING_ARROW_X_RIGHT, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
        );
    } else {
        g_oam::render(
                0,
                g_oam::g_bouncing_arrow,
                BOUNCING_ARROW_X_EDGE_LEFT,
                arrow_y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        g_oam::render(
                0,
                g_oam::g_bouncing_arrow,
                BOUNCING_ARROW_X_EDGE_RIGHT,
                arrow_y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    }
}
void dScStage_c::lc_render()
{
    s_level_clear_palette_timer = s_level_clear_palette_timer + g_frame_step;
    if (s_level_clear_palette_timer >= LC_PALETTE_CYCLE_FRAMES)
        s_level_clear_palette_timer = 0;

    if (g_level_clear_screen_active == 0)
        return;

    {
        void* p = load_file(ASSET_D_2D_UPR_COURSE_CLEAR_MESSAGE_NCL_BIN);
        GX_LoadOBJPltt(
                ((char*)p + (((unsigned int)s_level_clear_palette_timer >> LC_PALETTE_STEP_SHIFT) << 5)),
                LC_MESSAGE_PLTT_OFFSET,
                LC_MESSAGE_PLTT_SIZE
        );
        deallocate(p);
    }

    if (sublevel_to_level(g_last_course_sublevel) >= COURSE_KOOPA1
        && sublevel_to_level(g_last_course_sublevel) < COURSE_PEACH_SLIDER) {
        if (get_owner_language() == OS_LANGUAGE_SPANISH)
            g_oam::render(
                    0,
                    &g_oam::g_lc_congratulations_es,
                    STAGE_SCREEN_CENTER_X,
                    LC_CONGRATULATIONS_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
            g_oam::render(
                    0,
                    &g_oam::g_lc_congratulations_it,
                    STAGE_SCREEN_CENTER_X,
                    LC_CONGRATULATIONS_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_GERMAN)
            g_oam::render(
                    0,
                    &g_oam::g_lc_congratulations_de,
                    STAGE_SCREEN_CENTER_X,
                    LC_CONGRATULATIONS_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_FRENCH)
            g_oam::render(
                    0,
                    &g_oam::g_lc_congratulations_fr,
                    STAGE_SCREEN_CENTER_X,
                    LC_CONGRATULATIONS_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else
            g_oam::render(
                    0,
                    &g_oam::g_lc_congratulations,
                    STAGE_SCREEN_CENTER_X,
                    LC_CONGRATULATIONS_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
    }

    if (s_level_clear_new_record != 0) {
        if (g_level_clear_screen_active != 0 && sublevel_to_level(g_last_course_sublevel) >= COURSE_KOOPA1) {
            if (get_owner_language() == OS_LANGUAGE_SPANISH)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_es,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_BELOW_CONGRATS_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_it,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_BELOW_CONGRATS_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_GERMAN)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_de,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_BELOW_CONGRATS_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_FRENCH)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_fr,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_BELOW_CONGRATS_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_BELOW_CONGRATS_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
        } else {
            if (get_owner_language() == OS_LANGUAGE_SPANISH)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_es,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_it,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_GERMAN)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_de,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else if (get_owner_language() == OS_LANGUAGE_FRENCH)
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score_fr,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
            else
                g_oam::render(
                        0,
                        &g_oam::g_lc_high_score,
                        STAGE_SCREEN_CENTER_X,
                        LC_HIGH_SCORE_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
        }
    }

    if (g_level_clear_step == LC_STEP_MENU)
        render_bouncing_arrows();
}
void dScStage_c::lc_update()
{
    if (s_menu_highlight_delay != 0) {
        s_menu_highlight_delay = s_menu_highlight_delay - g_frame_step;
        if (s_menu_highlight_delay == 0)
            dScStage_c::update_menu_buttons(0);
    }
    if (s_menu_wait_timer != 0) {
        s_menu_wait_timer = s_menu_wait_timer - g_frame_step;
        return;
    }

    switch (g_level_clear_step) {
        case LC_STEP_INIT:
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x6800,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            DialogMessage::display_level_clear_text(MSG_LEVEL_CLEAR, sublevel_to_level(g_last_course_sublevel));
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
            s_menu_button_tile_offsets[LC_BUTTON_NO_SAVE]
                    = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, LC_BUTTON_NO_SAVE);
            s_num_menu_buttons = LC_NUM_BUTTONS;
            s_level_clear_new_record = 0;
            s_selected_menu_button = 0;
            dScStage_c::update_menu_buttons(1);
            set_bg3_offset(0, 0);
            g_main_screen_layers |= DISPLAY_LAYER_BG3;
            s_level_clear_coin_count = 0;
            g_level_clear_step = LC_STEP_COUNT_COINS;
            s_stop_music_during_fade = 0;
            if (g_num_coins[0] != 0)
                return;
            if (g_new_star_collected != 0) {
                Audio::play_sub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                s_stop_music_during_fade = 1;
            }
            s_menu_wait_timer = LC_COINS_DONE_WAIT_FRAMES;
            return;
        case LC_STEP_COUNT_COINS: {
            int level = sublevel_to_level(g_last_course_sublevel);
            if (g_num_coins[0] > s_level_clear_coin_count) {
                s_level_clear_coin_count += 1;
                if (s_level_clear_coin_count % COINS_PER_LIFE == 0) {
                    give_lives(1);
                    Audio::play_bank3_2_d(NCS_SE_SCT_1UP);
                }
                if (g_num_coins[0] == s_level_clear_coin_count) {
                    if (g_new_star_collected != 0) {
                        Audio::play_sub(
                                NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0
                        );
                        s_stop_music_during_fade = 1;
                    }
                    s_menu_wait_timer = LC_COINS_DONE_WAIT_FRAMES;
                    if (level < COURSE_KOOPA1) {
                        u8 coins = s_level_clear_coin_count;
                        if (SaveImage::get_coin_record(level) >= coins)
                            return;
                        SaveImage::set_coin_record_if_higher(level, coins);
                        s_level_clear_new_record = 1;
                        sound_play_bank2_2_d(NCS_SE_SYS_HIGH_SCORE);
                        return;
                    }
                    if (level < COURSE_KOOPA1)
                        return;
                    if (level >= COURSE_PEACH_SLIDER)
                        return;
                    sound_play_bank2_2_d(NCS_SE_SYS_HIGH_SCORE);
                    Audio::play_sub(
                            NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0
                    );
                    s_stop_music_during_fade = 1;
                    return;
                }
                sound_play_bank2_2_d(NCS_SE_SYS_COUNTUP);
                return;
            }
            if (s_level_clear_coin_count == 0 && level >= COURSE_KOOPA1 && level < COURSE_PEACH_SLIDER) {
                Audio::play_sub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                s_stop_music_during_fade = 1;
            }
            s_menu_wait_timer = LC_MENU_WAIT_FRAMES;
            g_num_coins[0] = 0;
            g_level_clear_step = LC_STEP_MENU_INIT;
            return;
        }
        case LC_STEP_MENU_INIT: {
            int t6;
            int t5;
            if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE) {
                G2_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x9000,
                        GX_BG_CHARBASE_0x10000
                );
            } else {
                G2_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x8000,
                        GX_BG_CHARBASE_0x10000
                );
            }
            g_num_coins[0] = 0;
            t6 = g_main_screen_layers ^ (DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
            t5 = g_sub_screen_layers ^ DISPLAY_LAYER_OBJ;
            set_bg2_offset(0, 0);
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            g_main_screen_layers |= DISPLAY_LAYER_BG2;
            g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            G2_SetBlendBrightness(t6 | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
            G2S_SetBlendBrightness(t5 | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
            g_level_clear_step = LC_STEP_MENU;
            return;
        }
        case LC_STEP_MENU: {
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == LC_BUTTON_SAVE_CONTINUE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == LC_BUTTON_SAVE_CONTINUE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = LC_BUTTON_SAVE_CONTINUE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    sound_play_bank2_2_d(NCS_SE_SYS_CLEAR_SAVE);
                    g_level_clear_step = LC_STEP_SAVE_INIT;
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == LC_BUTTON_SAVE_QUIT && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == LC_BUTTON_SAVE_QUIT)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = LC_BUTTON_SAVE_QUIT;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    sound_play_bank2_2_d(NCS_SE_SYS_CLEAR_SAVE_QUIT);
                    g_level_clear_step = LC_STEP_SAVE_INIT;
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (!((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                      && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, LC_BUTTON_NO_SAVE))
                              < MENU_BUTTON_HEIGHT)
                    && (s_selected_menu_button != LC_BUTTON_NO_SAVE || is_button_input_valid() == 0))
                    return;
                if (s_selected_menu_button == LC_BUTTON_NO_SAVE)
                    s_menu_highlight_delay = g_frame_step << 2;
                s_selected_menu_button = LC_BUTTON_NO_SAVE;
                dScStage_c::update_menu_buttons(0);
                s_menu_wait_timer = g_frame_step << 3;
                sound_play_bank2_2_d(NCS_SE_SYS_CLEAR_NOSAVE);
                g_level_clear_step = LC_STEP_CLOSE;
                if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        case LC_STEP_SAVE_INIT:
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x7000,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            g_level_clear_step = LC_STEP_SAVING;
            g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
            DialogMessage::display_save_status_text(MSG_SAVING);
            s_save_menu_timer = SAVE_STATUS_FRAMES;
            return;
        case LC_STEP_SAVING:
            if (s_save_menu_timer == 0)
                return;
            if (s_save_menu_timer == SAVE_STATUS_FRAMES) {
                SaveImage::save_current_file();
            } else if (s_save_menu_timer == SAVE_STATUS_FRAMES / 2) {
                DialogMessage::display_save_status_text(MSG_SAVED);
            }
            s_save_menu_timer = s_save_menu_timer - g_frame_step;
            if (s_save_menu_timer == 0)
                g_level_clear_step = LC_STEP_CLOSE;
            return;
        case LC_STEP_CLOSE:
            if (s_stop_music_during_fade != 0) {
                Audio::play_sub(NCS_BGM_HISCORE, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
                s_stop_music_during_fade = 0;
            }
            g_main_screen_layers &= ~(DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
            g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
            G2_BlendNone();
            if (s_selected_menu_button != LC_BUTTON_SAVE_QUIT) {
                g_meter_counter_slide_state = COUNTER_SLIDE_OUT;
            } else {
                dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
                g_meter_counter_slide_state = COUNTER_SLIDE_IDLE;
                Audio::stop_loaded_music_layer1(MUSIC_QUIT_FADE_FRAMES);
                {
                    int t = g_next_actor_update_mask | ACTOR_UPDATE_MASK_STAGE_ENDING;
                    g_next_actor_update_mask = t;
                    g_actor_update_mask = t;
                }
            }
            s_selected_menu_button = 0;
            g_level_clear_step = LC_STEP_INIT;
            s_level_clear_new_record = 0;
            g_level_clear_screen_active = 0;
            return;
        default:
            return;
    }
}

#pragma opt_strength_reduction off

void dScStage_c::check_camera_input()
{
    PadInputState* cam = g_controller_inputs;
    if ((u8)(g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) == 0
        && g_msg_box_open == 0) {
        int i = 0;
        int n1 = g_num_players;
        if (n1 > 0) {
            u8* st = g_camera_press_state;
            do {
                cam->pressed = 0;
                cam->held = 0;
                if (g_touch_info[i].held != 0) {
                    if (g_camera->m_flags & CAMERA_FLAG_USER_TURN) {
                        u8 state = g_controller_inputs[i].mode;
                        if ((state == CONTROLLER_MODE_STANDARD
                             && ((g_touch_info[i].x <= 88 && g_touch_info[i].y >= 138)
                                 || (g_touch_info[i].x >= 167 && g_touch_info[i].y >= 138)))
                            || (state == CONTROLLER_MODE_DUAL_HAND && g_touch_info[i].x >= 167
                                && g_touch_info[i].y >= 154)) {
                            if (is_touch_just_begun(i) || *st == CAMERA_TOUCH_ARROWS) {
                                u16 mask;
                                if ((state == CONTROLLER_MODE_STANDARD && g_touch_info[i].x < 43)
                                    || (g_touch_info[i].x >= 167 && g_touch_info[i].x < 209))
                                    mask = PAD_BUTTON_L;
                                else if ((state == CONTROLLER_MODE_STANDARD && g_touch_info[i].x >= 48
                                          && g_touch_info[i].x <= 88)
                                         || g_touch_info[i].x >= 214)
                                    mask = PAD_BUTTON_R;
                                else {
                                    mask = s_camera_touch_masks[i];
                                    if (mask == 0)
                                        mask = PAD_BUTTON_L;
                                }
                                if (is_touch_just_begun(i))
                                    cam->pressed |= mask;
                                else
                                    cam->pressed |= mask & (mask ^ s_camera_touch_masks[i]);
                                s_camera_touch_masks[i] = mask;
                                cam->held |= mask;
                                *st = CAMERA_TOUCH_ARROWS;
                            }
                        } else if (*st == CAMERA_TOUCH_ARROWS) {
                            *st = CAMERA_TOUCH_NONE;
                            s_camera_touch_masks[i] = 0;
                        }
                    }
                } else {
                    if (*st == CAMERA_TOUCH_ARROWS)
                        *st = CAMERA_TOUCH_NONE;
                    s_camera_touch_masks[i] = 0;
                }
                {
                    u8 controller_mode = g_controller_inputs[i].mode;
                    if (controller_mode != CONTROLLER_MODE_STANDARD) {
                        if (is_touch_just_begun(i)
                            && ((controller_mode == CONTROLLER_MODE_TOUCH && g_touch_info[i].x >= 215
                                 && g_touch_info[i].y >= 141)
                                || (controller_mode == CONTROLLER_MODE_DUAL_HAND && g_touch_info[i].x >= 215
                                    && g_touch_info[i].y >= 115 && g_touch_info[i].y < 151))) {
                            g_zoom_button_active_timer = ZOOM_BUTTON_ACTIVE_FRAMES;
                            cam->pressed |= PLAYER_INPUT_CAMERA_VIEW;
                            *st = CAMERA_TOUCH_ZOOM;
                            cam->touching = 0;
                        } else if (*st == CAMERA_TOUCH_ZOOM) {
                            if ((controller_mode == CONTROLLER_MODE_TOUCH && g_touch_info[i].x >= 213
                                 && g_touch_info[i].y >= 141)
                                || (controller_mode == CONTROLLER_MODE_DUAL_HAND && g_touch_info[i].x >= 213
                                    && g_touch_info[i].y >= 115 && g_touch_info[i].y < 151)) {
                                cam->touching = 0;
                            } else {
                                *st = CAMERA_TOUCH_NONE;
                            }
                        }
                    }
                }
                i++;
                cam++;
                st++;
            } while (i < g_num_players);
        }
    } else {
        int i = 0;
        u8* st;
        int n = g_num_players;
        if (n > 0) {
            st = g_camera_press_state;
            do {
                cam->pressed = 0;
                cam->held = 0;
                *st = CAMERA_TOUCH_NONE;
                i++;
                cam++;
                st++;
            } while (i < n);
        }
    }
}
#pragma opt_strength_reduction on
void dScStage_c::render_number(unsigned char num, int x, int y, bool b, int p5)
{
    int leading = 0;
    Mat2x2* mtx = 0;
    int i;

    for (i = 0; i < RENDER_NUMBER_MAX_DIGITS; i++) {
        int digit = num / s_decimal_divisors[i];
        if (digit != 0 || leading != 0 || i == RENDER_NUMBER_MAX_DIGITS - 1) {
            if (b == 0) {
                g_oam::render(true, g_oam::g_numbers[digit], x, y, p5, -1, mtx);
            } else {
                g_oam::render(false, g_oam::g_numbers[digit], x, y, p5, -1, 0);
            }
            leading = 1;
            x += RENDER_NUMBER_DIGIT_WIDTH;
        }
        num = num % s_decimal_divisors[i];
    }
}
void dScStage_c::ps_render()
{
    if (can_local_player_pause() != 0 && g_player_health[g_local_player_id] != 0
        && s_pause_state != PAUSE_STATE_NO_MENU && s_pause_state != PAUSE_STATE_SAVE_INIT
        && s_pause_state != PAUSE_STATE_SAVING
        && (s_pause_state < (unsigned)PAUSE_STATE_CONTROLS_INIT
            || s_pause_state > (unsigned)PAUSE_STATE_CONTROLS)) {
        dScStage_c::render_bouncing_arrows();
    }

    if (IsVsMode() && g_session_state == SESSION_NONE) {
        g_oam::render(
                0, &g_oam::g_vs_pause, STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
        );
    } else if (s_pause_state == PAUSE_STATE_CASTLE
               || (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
                   && (s_pause_state < (unsigned)PAUSE_STATE_CONTROLS_INIT
                       || s_pause_state > (unsigned)PAUSE_STATE_CONTROLS))) {
        int star;
        unsigned char x;
        unsigned char star_count;
        int shown;
        int missing;
        shown = 0;
        missing = 0;
        star_count = count_stars_collected_in_level_to_display(s_pause_displayed_course);
        if (is_star_collected(s_pause_displayed_course, 0) != 0) {
            star_count -= 1;
        }
        if (s_pause_state == PAUSE_STATE_CASTLE && s_course_arrows_hidden == 0) {
            if (s_pressed_pause_arrow == PAUSE_ARROW_PREV_PAGE) {
                g_oam::render(
                        0,
                        &g_oam::g_arrow_pointing_left,
                        PAUSE_ARROW_LEFT_X_PRESSED,
                        PAUSE_ARROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
                g_oam::render_sub(
                        &g_oam::g_arrow_pointing_left, PAUSE_ARROW_LEFT_X_PRESSED, PAUSE_ARROW_SUB_Y
                );
            } else {
                g_oam::render(
                        0,
                        &g_oam::g_arrow_pointing_left,
                        PAUSE_ARROW_LEFT_X,
                        PAUSE_ARROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
                g_oam::render_sub(&g_oam::g_arrow_pointing_left, PAUSE_ARROW_LEFT_X, PAUSE_ARROW_SUB_Y);
            }
            if (s_pressed_pause_arrow == PAUSE_ARROW_NEXT_PAGE) {
                g_oam::render(
                        0,
                        &g_oam::g_arrow_pointing_right,
                        PAUSE_ARROW_RIGHT_X_PRESSED,
                        PAUSE_ARROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
                g_oam::render_sub(
                        &g_oam::g_arrow_pointing_right, PAUSE_ARROW_RIGHT_X_PRESSED, PAUSE_ARROW_SUB_Y
                );
            } else {
                g_oam::render(
                        0,
                        &g_oam::g_arrow_pointing_right,
                        PAUSE_ARROW_RIGHT_X,
                        PAUSE_ARROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
                g_oam::render_sub(&g_oam::g_arrow_pointing_right, PAUSE_ARROW_RIGHT_X, PAUSE_ARROW_SUB_Y);
            }
        }
        if (s_pause_displayed_course != PAUSE_PAGE_TOTAL) {
            x = STAR_ROW_X;
            star = 1;
            if (star_count != 0) {
                do {
                    if (is_star_collected(s_pause_displayed_course, star) != 0) {
                        g_oam::render(false, &g_oam::g_mm_small_star, x, STAR_ROW_Y, -1, -1, 0);
                        shown = (shown + 1) & 0xff;
                    } else {
                        g_oam::render(false, &g_oam::g_small_star_empty, x, STAR_ROW_Y, -1, -1, 0);
                        missing = 1;
                    }
                    x += STAR_ROW_STEP;
                    star += 1;
                } while (shown != star_count);
            }
            if (missing == 0 && star_count != NUM_STARS_PER_COURSE) {
                g_oam::render(false, &g_oam::g_small_star_empty, x, STAR_ROW_Y, -1, -1, 0);
            }
            unsigned char coin_record = SaveImage::get_coin_record(s_pause_displayed_course);
            g_oam::render(false, &g_oam::COIN, 112, 112, -1, -1, 0);
            g_oam::render(false, &g_oam::g_times, 128, 120, -1, -1, 0);
            render_number(coin_record, 136, 112, 1, 8);
            if (is_star_collected(s_pause_displayed_course, 0) != 0) {
                g_oam::render(false, &g_oam::g_mm_small_star, 176, 120, -1, -1, 0);
            }
        } else {
            g_oam::render(false, &g_oam::g_mm_small_star, 112, 96, -1, -1, 0);
            g_oam::render(false, &g_oam::g_times, 128, 96, -1, -1, 0);
            render_number(count_stars_collected_in_level_to_display(COURSE_CASTLE), 136, 88, 1, 8);
        }
    } else if (g_main_screen_layers & DISPLAY_LAYER_BG3) {
        if (s_pause_displayed_course < PAUSE_PAGE_TOTAL) {
            unsigned char r4v = count_stars_collected_in_level_to_display(s_pause_displayed_course);
            g_oam::render(false, &g_oam::g_mm_small_star, 88, 140, -1, -1, 0);
            g_oam::render(false, &g_oam::g_times, 104, 140, -1, -1, 0);
            render_number(r4v, 112, 132, 1, 1);
            unsigned char r4v2 = SaveImage::get_coin_record(s_pause_displayed_course);
            g_oam::render(false, &g_oam::COIN, 136, 132, -1, -1, 0);
            g_oam::render(false, &g_oam::g_times, 152, 140, -1, -1, 0);
            render_number(r4v2, 160, 132, 1, 1);
        }
        if (s_pause_state == PAUSE_STATE_NO_MENU) {
            g_oam::render_sub(&g_oam::g_pause, STAGE_SCREEN_CENTER_X, 96);
        }
    }

    unsigned char pause_state = s_pause_state;
    if ((unsigned char)(pause_state + (u8)-PAUSE_STATE_CONTROLS_INIT)
        <= PAUSE_STATE_CONTROLS - PAUSE_STATE_CONTROLS_INIT) {
        if (s_selected_menu_button == CONTROLS_ROW_OK_BACK) {
            if (s_back_button_selected == 0) {
                if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                    g_oam::render(
                            true, &g_oam::g_tiny_star, 70, ((s_selected_menu_button * 5) + 6) * 8, -1, -1, 0
                    );
                } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                    g_oam::render(
                            true, &g_oam::g_tiny_star, 78, ((s_selected_menu_button * 5) + 6) * 8, -1, -1, 0
                    );
                } else {
                    g_oam::render(
                            true, &g_oam::g_tiny_star, 86, ((s_selected_menu_button * 5) + 6) * 8, -1, -1, 0
                    );
                }
            } else {
                g_oam::render(
                        true, &g_oam::g_tiny_star, 206, ((s_selected_menu_button * 5) + 6) * 8, -1, -1, 0
                );
            }
        } else {
            g_oam::render(true, &g_oam::g_tiny_star, 38, ((s_selected_menu_button * 5) + 6) * 8, -1, -1, 0);
        }
        if (get_owner_language() == OS_LANGUAGE_SPANISH) {
            g_oam::render(
                    0,
                    g_controller_mode_texts_es[s_selected_controller_mode],
                    STAGE_SCREEN_CENTER_X,
                    PAUSE_LABEL_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
            return;
        }
        if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
            g_oam::render(
                    0,
                    g_controller_mode_texts_it[s_selected_controller_mode],
                    STAGE_SCREEN_CENTER_X,
                    PAUSE_LABEL_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
            return;
        }
        if (get_owner_language() == OS_LANGUAGE_GERMAN) {
            g_oam::render(
                    0,
                    g_controller_mode_texts_de[s_selected_controller_mode],
                    STAGE_SCREEN_CENTER_X,
                    PAUSE_LABEL_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
            return;
        }
        if (get_owner_language() == OS_LANGUAGE_FRENCH) {
            g_oam::render(
                    0,
                    g_controller_mode_texts_fr[s_selected_controller_mode],
                    STAGE_SCREEN_CENTER_X,
                    PAUSE_LABEL_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
            return;
        }
        g_oam::render(
                0,
                g_oam::g_controller_mode_texts[s_selected_controller_mode],
                STAGE_SCREEN_CENTER_X,
                PAUSE_LABEL_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        return;
    }

    if (pause_state != PAUSE_STATE_OPTIONS) {
        return;
    }

    if (s_selected_menu_button == OPTIONS_ROW_OK_BACK) {
        if (s_back_button_selected == 0) {
            if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                g_oam::render(true, &g_oam::g_tiny_star, 70, 168, -1, -1, 0);
            } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                g_oam::render(true, &g_oam::g_tiny_star, 78, 168, -1, -1, 0);
            } else {
                g_oam::render(true, &g_oam::g_tiny_star, 86, 168, -1, -1, 0);
            }
        } else {
            g_oam::render(true, &g_oam::g_tiny_star, 206, 168, -1, -1, 0);
        }
    } else {
        g_oam::render(true, &g_oam::g_tiny_star, 14, ((s_selected_menu_button * 6) + 7) * 8, -1, -1, 0);
    }

    if (s_pressed_pause_arrow == OPTIONS_ARROW_LEFT) {
        g_oam::render(true, &g_oam::g_small_arrow_pointing_left, 98, 56, -1, -1, 0);
    } else {
        g_oam::render(true, &g_oam::g_small_arrow_pointing_left, 100, 56, -1, -1, 0);
    }

    if (s_pressed_pause_arrow == OPTIONS_ARROW_RIGHT) {
        g_oam::render(true, &g_oam::g_small_arrow_pointing_right, 246, 56, -1, -1, 0);
        return;
    }
    g_oam::render(true, &g_oam::g_small_arrow_pointing_right, 244, 56, -1, -1, 0);
}

void dScStage_c::ps_update_ok_and_back_buttons(bool b)
{
    int sl;
    int i;
    int base;
    int normal_palette;
    int idx;
    int highlight_palette;
    int j;

    if (get_owner_language() == OS_LANGUAGE_SPANISH || get_owner_language() == OS_LANGUAGE_GERMAN)
        base = NUM_OK_BACK_BUTTONS;
    else
        base = 0;

    for (i = 0; i < NUM_OK_BACK_BUTTONS; i++) {
        highlight_palette = MENU_PLTT_HIGHLIGHT;
        normal_palette = MENU_PLTT_NORMAL;

        if (b) {
            sl = normal_palette;
        } else {
            int v;
            if (s_num_menu_buttons == s_selected_menu_button && s_back_button_selected == i
                && s_menu_highlight_delay == 0)
                v = highlight_palette;
            else
                v = normal_palette;
            sl = (u16)v;
        }

        idx = i + base;
        u16* scr = (u16*)G2S_GetBG1ScrPtr() + s_ok_back_button_tile_offsets[idx];
        for (j = 0; j < s_ok_back_button_tile_widths[idx]; j++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | sl;
            scr++;
        }
    }
}
void dScStage_c::ps_update_save_menu(bool b)
{
    u16 v;
    int i;
    for (i = 0; i < SAVE_MENU_NUM_BUTTONS; i++) {
        int j;
        u16* p;
        if (b != 0) {
            v = MENU_PLTT_NORMAL;
        } else {
            unsigned int t;
            if (s_selected_menu_button == i && s_menu_highlight_delay == 0)
                t = MENU_PLTT_HIGHLIGHT;
            else
                t = MENU_PLTT_NORMAL;
            v = t;
        }
        p = (u16*)G2S_GetBG1ScrPtr() + s_save_menu_button_tile_offsets[i];
        for (j = 0; j < SAVE_MENU_BUTTON_TILES; j++) {
            p[0] = (p[0] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_1] = (p[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_2] = (p[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_3] = (p[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            p++;
        }
    }
}
void dScStage_c::ps_update_options_menu()
{
    int i;
    int j;
    int counter;
    u16 sel;
    u16* scr;
    u16 v;

    sel = (s_sound_box_flash_timer != 0) ? OPTIONS_PLTT_BOX_NORMAL : OPTIONS_PLTT_BOX_HIGHLIGHT;
    scr = (u16*)G2S_GetBG1ScrPtr() + OPTIONS_SOUND_BOX_TILE_OFFSET;
    for (j = 0; j < OPTIONS_SOUND_BOX_TILES; j++) {
        scr[0] = (scr[0] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | sel;
        scr++;
    }

    for (j = 0; j < OPTIONS_NUM_ROWS; j++) {
        scr = (u16*)G2S_GetBG1ScrPtr() + s_options_menu_button_tile_offsets[j];
        v = (s_selected_menu_button == j) ? OPTIONS_PLTT_ROW_HIGHLIGHT : OPTIONS_PLTT_ROW_NORMAL;
        counter = 0;
        for (; counter < OPTIONS_ROW_TILES; counter++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            scr++;
        }
    }

    for (i = 0; i < OPTIONS_NUM_BACKLIGHT_BUTTONS; i++) {
        scr = (u16*)G2S_GetBG1ScrPtr() + s_backlight_button_tile_offsets[i];
        v = (s_selected_backlight_button == i && s_backlight_flash_timer == 0) ? OPTIONS_PLTT_BOX_HIGHLIGHT
                                                                               : OPTIONS_PLTT_BOX_NORMAL;
        counter = 0;
        for (; counter < OPTIONS_BACKLIGHT_BUTTON_TILES; counter++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            scr++;
        }
    }
}
void dScStage_c::update_menu_buttons(bool b)
{
    int i;
    for (i = 0; i < s_num_menu_buttons; i++) {
        unsigned int v;
        int j;
        u16* p;
        p = (u16*)G2S_GetBG1ScrPtr() + s_menu_button_tile_offsets[i];
        if (b == 0) {
            if (s_selected_menu_button == i && s_menu_highlight_delay == 0) {
                v = MENU_PLTT_HIGHLIGHT;
            } else {
                v = MENU_PLTT_NORMAL;
            }

            v = (u16)v;
        } else {
            v = MENU_PLTT_NORMAL;
        }
        if (g_game_paused != GAME_PAUSE_NONE) {
            u8 t = (s_pause_state + (u8)-PAUSE_STATE_CONTROLS_INIT);
            if (t <= PAUSE_STATE_CONTROLS - PAUSE_STATE_CONTROLS_INIT) {
                v = (u16)(v + CONTROLS_PLTT_SHIFT);
            }
        }
        for (j = 0; j < BG_SCR_WIDTH_TILES; j++) {
            p[0] = (p[0] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_1] = (p[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_2] = (p[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_3] = (p[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            p++;
        }
    }
}

void dScStage_c::ps_cleanup()
{
    if (s_paused_during_timer) {
        g_race_timer.start_timer();
        s_paused_during_timer = 0;
    }
    g_main_screen_layers &= ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
    if (s_stop_music_during_fade == 0)
        Audio::unpause_music();
    else
        Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
    s_pause_input_lockout = PAUSE_INPUT_LOCKOUT_FRAMES;
    G2_BlendNone();
    G2S_BlendNone();
    s_stop_music_during_fade = 0;
    g_game_paused = GAME_PAUSE_NONE;
}
static inline int is_touch_pressed(u8 held, u8 slot)
{
    return held != 0 && g_touch_info[slot].edge != 0;
}

#pragma opt_common_subs off
void dScStage_c::ps_update()
{
    u8 found;
    u8 changed;
    s32 pressed;

    if (s_pause_arrow_press_timer != 0) {
        s_pause_arrow_press_timer = s_pause_arrow_press_timer - g_frame_step;
        if (s_pause_arrow_press_timer == 0)
            s_pressed_pause_arrow = 0;
    }
    if (s_sound_box_flash_timer != 0) {
        s_sound_box_flash_timer = s_sound_box_flash_timer - g_frame_step;
        if (s_sound_box_flash_timer == 0)
            dScStage_c::ps_update_options_menu();
    }
    if (s_menu_highlight_delay != 0) {
        s_menu_highlight_delay = s_menu_highlight_delay - g_frame_step;
        if (s_menu_highlight_delay == 0) {
            u8 st = s_pause_state;
            if (st == PAUSE_STATE_CONTROLS || st == PAUSE_STATE_OPTIONS) {
                if (s_ok_back_row_pressed != 0) {
                    s_ok_back_row_pressed = 0;
                    dScStage_c::ps_update_ok_and_back_buttons(0);
                } else if (st == PAUSE_STATE_CONTROLS) {
                    dScStage_c::update_menu_buttons(0);
                }
            } else if ((u8)(st + (u8)-PAUSE_STATE_DONT_SAVE)
                       <= PAUSE_STATE_DONT_SAVE_DONE - PAUSE_STATE_DONT_SAVE) {
                dScStage_c::ps_update_save_menu(0);
            } else {
                dScStage_c::update_menu_buttons(0);
            }
        }
    }
    if (s_backlight_flash_timer != 0) {
        s_backlight_flash_timer = s_backlight_flash_timer - g_frame_step;
        if (s_backlight_flash_timer == 0)
            dScStage_c::ps_update_options_menu();
    }
    if (s_options_repaint_timer != 0) {
        s_options_repaint_timer = s_options_repaint_timer - g_frame_step;
        if (s_options_repaint_timer == 0)
            dScStage_c::ps_update_options_menu();
    }
    if (s_menu_wait_timer != 0) {
        s_menu_wait_timer = s_menu_wait_timer - g_frame_step;
        return;
    }

    {
        u8 nxt = s_next_pause_state;
        u8 cur = s_pause_state;
        if (cur != nxt)
            s_pause_state = nxt;
    }

    switch (s_pause_state) {
        case PAUSE_STATE_CASTLE_INIT: {
            u8 i;
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x6000,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x9000,
                    GX_BG_CHARBASE_0x10000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x8000,
                    GX_BG_CHARBASE_0x10000
            );
            i = 0;
            do {
                if (count_stars_collected_in_level_to_display(i) != 0)
                    break;
                i = (i + 1);
            } while (i < PAUSE_PAGE_TOTAL);
            if (i == PAUSE_PAGE_TOTAL) {
                s_pause_displayed_course = i;
                s_course_arrows_hidden = 1;
            } else {
                if (sublevel_to_level(g_last_course_sublevel) >= COURSE_KOOPA1) {
                    s_pause_displayed_course = COURSE_KOOPA1;
                } else {
                    s_pause_displayed_course = sublevel_to_level(g_last_course_sublevel);
                }
                s_course_arrows_hidden = 0;
            }
            DialogMessage::show_text_box(s_course_name_message_ids[s_pause_displayed_course]);
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 1);
            s_menu_button_tile_offsets[PAUSE_BUTTON_OPTIONS]
                    = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_OPTIONS);
            s_menu_button_tile_offsets[PAUSE_BUTTON_QUIT]
                    = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_QUIT);
            s_num_menu_buttons = PAUSE_NUM_BUTTONS;
            s_selected_menu_button = 0;
            dScStage_c::update_menu_buttons(1);
            s_ok_back_row_pressed = 0;
            dScStage_c::ps_update_ok_and_back_buttons(1);
            set_bg1_offset(0, 0);
            set_bg2_offset(0, 0);
            set_bg3_offset(0, 0);
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            g_main_screen_layers |= DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
            g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            s_next_pause_state = PAUSE_STATE_CASTLE;
            return;
        }
        case PAUSE_STATE_CASTLE: {
            if (s_pause_input_lockout != 0)
                return;
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, 0)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_CONTINUE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_CONTINUE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_CONTINUE;
                    s_menu_wait_timer = g_frame_step << 3;
                    dScStage_c::update_menu_buttons(0);
                    g_game_paused = GAME_PAUSE_CLOSING;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
                    if ((u8)(g_touch_info[g_active_player_slot].x - 40) < 176)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, 1)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_CONTROLS && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_CONTROLS)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_CONTROLS;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_CONTROLS_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_KEY);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_OPTIONS))
                             < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_OPTIONS && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_OPTIONS)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_OPTIONS;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_OPTIONS_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OPTION);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_QUIT))
                             < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_QUIT && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_QUIT)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_QUIT;
                    s_menu_wait_timer = g_frame_step << 3;
                    dScStage_c::update_menu_buttons(0);
                    s_next_pause_state = PAUSE_STATE_QUIT_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_QUIT);
                    if ((u8)(g_touch_info[g_active_player_slot].x - 40) < 176)
                        return;
                    return;
                }
            }
            if (s_course_arrows_hidden != 0)
                return;
            {
                found = 0;
                changed = 0;
                do {
                    u8 sl2;
                    u8 a;
                    u8 vx;
                    pressed = 0;
                    sl2 = g_active_player_slot;
                    {
                        u8 aa = g_touch_info[sl2].held;
                        a = aa;
                    }
                    if ((a != 0) && (g_touch_info[sl2].edge != 0)) {
                        pressed = 1;
                    }
                    if ((pressed != 0) && ((vx = g_touch_info[sl2].x) < PAUSE_ARROW_ZONE_WIDTH)
                        && (g_touch_info[sl2].y < PAUSE_ARROW_ZONE_HEIGHT)) {
                        s_pause_displayed_course = (s_pause_displayed_course - 1);
                        changed = 1;
                        if (s_pause_displayed_course == PAUSE_PAGE_UNDERFLOW)
                            s_pause_displayed_course = PAUSE_PAGE_TOTAL;

                        {
                            u8* p0 = &s_pause_arrow_press_timer;
                            u8* p1 = &s_pause_arrow_press_timer;
                            u8* p = ((vx & 0xff) < PAUSE_ARROW_ZONE_WIDTH) ? p0 : p1;
                            s_pressed_pause_arrow = PAUSE_ARROW_PREV_PAGE;
                            *p = (g_frame_step * PAUSE_ARROW_PRESS_FRAMES);
                        }
                    } else {
                        if (is_touch_pressed(a, sl2)) {
                            if (((u8)(g_touch_info[sl2].x - PAUSE_ARROW_RIGHT_ZONE_X) < PAUSE_ARROW_ZONE_WIDTH
                                )
                                && (g_touch_info[sl2].y < PAUSE_ARROW_ZONE_HEIGHT)) {
                                s_pause_displayed_course = (s_pause_displayed_course + 1);
                                s_pressed_pause_arrow = PAUSE_ARROW_NEXT_PAGE;
                                changed = 1;
                                if (s_pause_displayed_course == PAUSE_NUM_PAGES) {
                                    s_pause_displayed_course = 0;
                                }
                                s_pause_arrow_press_timer = (g_frame_step * PAUSE_ARROW_PRESS_FRAMES);
                            }
                        }
                    }
                    if ((s_pause_displayed_course == PAUSE_PAGE_TOTAL)
                        || (count_stars_collected_in_level_to_display(s_pause_displayed_course) != 0)) {
                        found = 1;
                        if (s_pressed_pause_arrow == PAUSE_ARROW_PREV_PAGE) {
                            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_CURSOR_L);
                        } else if (s_pressed_pause_arrow == PAUSE_ARROW_NEXT_PAGE) {
                            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_CURSOR_R);
                        }
                    }
                } while (found == 0);
            }
            if (changed == 0)
                return;
            DialogMessage::display_text(s_course_name_message_ids[s_pause_displayed_course]);
            return;
        }
        case PAUSE_STATE_COURSE_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x6000,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x8000,
                    GX_BG_CHARBASE_0x10000
            );
            s_next_pause_state = PAUSE_STATE_COURSE;
            s_pause_displayed_course = sublevel_to_level(g_current_sublevel);
            DialogMessage::display_pause_text(MSG_PAUSE_COURSE, s_pause_displayed_course);
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, 1);
            s_menu_button_tile_offsets[PAUSE_BUTTON_OPTIONS]
                    = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_OPTIONS);
            s_menu_button_tile_offsets[PAUSE_BUTTON_EXIT_COURSE]
                    = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_EXIT_COURSE);
            s_num_menu_buttons = PAUSE_NUM_BUTTONS;
            s_selected_menu_button = 0;
            dScStage_c::update_menu_buttons(1);
            set_bg3_offset(0, 0);
            g_main_screen_layers |= DISPLAY_LAYER_BG3;
            if (can_local_player_pause() != 0 && g_player_health[g_local_player_id] != 0) {
                set_bg2_offset(0, 0);
                set_sub_bg0_offset(0, 0);
                set_sub_bg1_offset(0, 0);
                g_main_screen_layers |= DISPLAY_LAYER_BG2;
                g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
                return;
            }
            s_next_pause_state = PAUSE_STATE_NO_MENU;
            return;
        }
        case PAUSE_STATE_COURSE: {
            if (s_pause_input_lockout != 0)
                return;
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, 0)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_CONTINUE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_CONTINUE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_CONTINUE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    g_game_paused = GAME_PAUSE_CLOSING;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, 1)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_CONTROLS && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_CONTROLS)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_CONTROLS;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_CONTROLS_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_KEY);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_OPTIONS))
                             < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == PAUSE_BUTTON_OPTIONS && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == PAUSE_BUTTON_OPTIONS)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = PAUSE_BUTTON_OPTIONS;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_OPTIONS_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OPTION);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (!((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                      && (u8)(g_touch_info[slot].y
                              - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_EXIT_COURSE))
                              < MENU_BUTTON_HEIGHT)
                    && (s_selected_menu_button != PAUSE_BUTTON_EXIT_COURSE || is_button_input_valid() == 0))
                    return;
                if (s_selected_menu_button == PAUSE_BUTTON_EXIT_COURSE)
                    s_menu_highlight_delay = g_frame_step << 2;
                s_selected_menu_button = PAUSE_BUTTON_EXIT_COURSE;
                dScStage_c::update_menu_buttons(0);
                s_menu_wait_timer = g_frame_step << 3;
                s_next_pause_state = PAUSE_STATE_EXIT_COURSE;
                sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_EXIT_COURSE);
                return;
            }
        }
        case PAUSE_STATE_VS_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x6800,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            G2_SetBG2ControlText(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x8000,
                    GX_BG_CHARBASE_0x10000
            );
            s_next_pause_state = PAUSE_STATE_VS;
            DialogMessage::display_pause_text_vs(0);
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
            s_menu_button_tile_offsets[VS_PAUSE_BUTTON_QUIT]
                    = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, VS_PAUSE_BUTTON_QUIT);
            s_num_menu_buttons = VS_PAUSE_NUM_BUTTONS;
            s_selected_menu_button = 0;
            dScStage_c::update_menu_buttons(1);
            if (can_local_player_pause() == 0) {
                s_next_pause_state = PAUSE_STATE_NO_MENU;
                return;
            }
            set_bg2_offset(0, 0);
            set_bg3_offset(0, 0);
            g_main_screen_layers |= DISPLAY_LAYER_BG2;
            g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            return;
        }
        case PAUSE_STATE_VS: {
            if (s_pause_input_lockout != 0)
                return;
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == VS_PAUSE_BUTTON_CONTINUE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == VS_PAUSE_BUTTON_CONTINUE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = VS_PAUSE_BUTTON_CONTINUE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    g_game_paused = GAME_PAUSE_CLOSING;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == VS_PAUSE_BUTTON_EXIT_COURSE && is_button_input_valid() != 0
                    )) {
                    if (s_selected_menu_button == VS_PAUSE_BUTTON_EXIT_COURSE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = VS_PAUSE_BUTTON_EXIT_COURSE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_EXIT_COURSE;
                    g_vs_exiting_course = 1;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_EXIT_COURSE);
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (!((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                      && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, VS_PAUSE_BUTTON_QUIT))
                              < MENU_BUTTON_HEIGHT)
                    && (s_selected_menu_button != VS_PAUSE_BUTTON_QUIT || is_button_input_valid() == 0))
                    return;
                if (s_selected_menu_button == VS_PAUSE_BUTTON_QUIT)
                    s_menu_highlight_delay = g_frame_step << 2;
                s_selected_menu_button = VS_PAUSE_BUTTON_QUIT;
                dScStage_c::update_menu_buttons(0);
                s_menu_wait_timer = g_frame_step << 3;
                s_next_pause_state = PAUSE_STATE_VS_QUIT;
                g_vs_exiting_course = 1;
                sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_QUIT);
                return;
            }
        }
        case PAUSE_STATE_VS_QUIT: {
            dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
            g_actor_update_mask = g_next_actor_update_mask;
            s_stop_music_during_fade = 1;
            dScStage_c::ps_cleanup();
            return;
        }
        case PAUSE_STATE_CONTROLS_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x7800,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            if (s_paused_with_select != 0) {
                if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                    load_compressed_file_at(
                            FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
                    load_compressed_file_at(
                            FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                    load_compressed_file_at(
                            FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
                    load_compressed_file_at(
                            FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else {
                    load_compressed_file_at(
                            FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                }
            } else {
                if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                    load_compressed_file_at(
                            FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
                    load_compressed_file_at(
                            FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                    load_compressed_file_at(
                            FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
                    load_compressed_file_at(
                            FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                } else {
                    load_compressed_file_at(
                            FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN, G2S_GetBG1ScrPtr()
                    );
                }
            }
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 1);
            s_menu_button_tile_offsets[CONTROLLER_MODE_DUAL_HAND]
                    = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, CONTROLLER_MODE_DUAL_HAND);
            s_num_menu_buttons = CONTROLS_NUM_MODE_ROWS;
            s_next_pause_state = PAUSE_STATE_CONTROLS;
            {
                u8 cur = g_controller_inputs[g_active_player_slot].mode;
                s_selected_controller_mode = cur;
                s_selected_menu_button = cur;
            }
            dScStage_c::update_menu_buttons(0);
            DialogMessage::display_controller_mode_text(MSG_CONTROLLER_MODE);
            REG_BG2CNT = (((s_selected_controller_mode + CONTROLS_BG2_MAP_BASE) << 8)
                          | (REG_BG2CNT & CONTROLS_BG2CNT_KEEP_MASK))
                    | CONTROLS_BG2CNT_CHAR_BASE;
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            G2S_SetBG0Offset(0, 0);
            G2S_SetBG1Offset(0, 0);
            s_back_button_selected = 0;
            s_ok_back_row_pressed = 0;
            dScStage_c::ps_update_ok_and_back_buttons(1);
            set_bg2_offset(0, 0);
            g_main_screen_layers &= ~DISPLAY_LAYER_BG1;
            g_main_screen_layers |= DISPLAY_LAYER_BG2;
            g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
            g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            return;
        }
        case PAUSE_STATE_CONTROLS: {
            u8 slot;
            u8 ty;
            u8 tx;
            u8 relx;
            u8 firstw;
            if (s_pause_input_lockout != 0)
                return;
            if (g_touch_info[g_active_player_slot].held == 0) {
                if (is_button_input_valid() == 0)
                    return;
            }
            if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                slot = g_active_player_slot;
                firstw = CONTROLS_OK_WIDTH_ES;
                tx = g_touch_info[slot].x;
                relx = (tx - CONTROLS_OK_X_ES);
            } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                slot = g_active_player_slot;
                firstw = CONTROLS_OK_WIDTH_DE;
                tx = g_touch_info[slot].x;
                relx = (tx - CONTROLS_OK_X_DE);
            } else {
                slot = g_active_player_slot;
                firstw = CONTROLS_OK_WIDTH;
                tx = g_touch_info[slot].x;
                relx = (tx - CONTROLS_OK_X);
            }
            ty = g_touch_info[slot].y;
            if ((u8)(ty - CONTROLS_ROW_Y(0)) < CONTROLS_ROW_HIT_HEIGHT) {
                if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(0)) >= MENU_BUTTON_HEIGHT)
                    return;
                if (s_last_small_button == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_STANDARD)) {
                    int t = 0;
                    if (g_touch_info[slot].held != 0) {
                        if (g_touch_info[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0)
                        return;
                }
                s_last_small_button = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_STANDARD);
                G2_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x6800,
                        GX_BG_CHARBASE_0x10000
                );
                s_menu_highlight_delay = g_frame_step << 2;
                {
                    u8 a = g_touch_info[slot].held;
                    if (a == 0
                        || (is_touch_pressed(a, slot)
                            && s_selected_controller_mode == CONTROLLER_MODE_STANDARD)) {
                        s_selected_controller_mode = CONTROLLER_MODE_STANDARD;
                        set_controller_mode(CONTROLLER_MODE_STANDARD);
                        s_menu_wait_timer = g_frame_step << 3;
                        sound_play_bank2_2_d(NCS_SE_MGH_KEY_DECIDE);
                        g_game_paused = GAME_PAUSE_CLOSING;
                    } else {
                        s_selected_controller_mode = CONTROLLER_MODE_STANDARD;
                        s_ok_back_row_pressed = 0;
                        dScStage_c::ps_update_ok_and_back_buttons(0);
                        sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
                    }
                    s_selected_menu_button = CONTROLLER_MODE_STANDARD;
                    dScStage_c::update_menu_buttons(0);
                    return;
                }
            } else if ((u8)(ty - CONTROLS_ROW_Y(CONTROLLER_MODE_TOUCH)) < CONTROLS_ROW_HIT_HEIGHT) {
                if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(CONTROLLER_MODE_TOUCH)) >= MENU_BUTTON_HEIGHT)
                    return;
                if (s_last_small_button == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_TOUCH)) {
                    int t = 0;
                    if (g_touch_info[slot].held != 0) {
                        if (g_touch_info[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0)
                        return;
                }
                s_last_small_button = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_TOUCH);
                G2_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x7000,
                        GX_BG_CHARBASE_0x10000
                );
                s_menu_highlight_delay = g_frame_step << 2;
                {
                    u8 a = g_touch_info[slot].held;
                    if (a == 0
                        || (is_touch_pressed(a, slot) && s_selected_controller_mode == CONTROLLER_MODE_TOUCH
                        )) {
                        s_selected_controller_mode = CONTROLLER_MODE_TOUCH;
                        set_controller_mode(CONTROLLER_MODE_TOUCH);
                        s_menu_wait_timer = g_frame_step << 3;
                        sound_play_bank2_2_d(NCS_SE_MGH_KEY_DECIDE);
                        g_game_paused = GAME_PAUSE_CLOSING;
                    } else {
                        s_selected_controller_mode = CONTROLLER_MODE_TOUCH;
                        s_ok_back_row_pressed = 0;
                        dScStage_c::ps_update_ok_and_back_buttons(0);
                        sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
                    }
                    s_selected_menu_button = CONTROLLER_MODE_TOUCH;
                    dScStage_c::update_menu_buttons(0);
                    return;
                }
            } else if ((u8)(ty - CONTROLS_ROW_Y(CONTROLLER_MODE_DUAL_HAND)) < CONTROLS_ROW_HIT_HEIGHT) {
                if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(CONTROLLER_MODE_DUAL_HAND)) >= MENU_BUTTON_HEIGHT)
                    return;
                if (s_last_small_button == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_DUAL_HAND)) {
                    int t = 0;
                    if (g_touch_info[slot].held != 0) {
                        if (g_touch_info[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0)
                        return;
                }
                s_last_small_button = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_DUAL_HAND);
                G2_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x7800,
                        GX_BG_CHARBASE_0x10000
                );
                s_menu_highlight_delay = g_frame_step << 2;
                {
                    u8 a = g_touch_info[slot].held;
                    if (a == 0
                        || (is_touch_pressed(a, slot)
                            && s_selected_controller_mode == CONTROLLER_MODE_DUAL_HAND)) {
                        s_selected_controller_mode = CONTROLLER_MODE_DUAL_HAND;
                        set_controller_mode(CONTROLLER_MODE_DUAL_HAND);
                        s_menu_wait_timer = g_frame_step << 3;
                        sound_play_bank2_2_d(NCS_SE_MGH_KEY_DECIDE);
                        g_game_paused = GAME_PAUSE_CLOSING;
                    } else {
                        s_selected_controller_mode = CONTROLLER_MODE_DUAL_HAND;
                        s_ok_back_row_pressed = 0;
                        dScStage_c::ps_update_ok_and_back_buttons(0);
                        sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
                    }
                    s_selected_menu_button = CONTROLLER_MODE_DUAL_HAND;
                    dScStage_c::update_menu_buttons(0);
                    return;
                }
            } else {
                int t = 0;
                u8 touch_held = g_touch_info[slot].held;
                if (touch_held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        t = 1;
                }
                if ((t != 0 && relx < firstw && (u8)(ty - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT)
                    || (s_paused_with_select == 0 && is_touch_pressed(touch_held, slot)
                        && (u8)(tx - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT
                        && (u8)(ty - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT)
                    || is_button_input_valid() != 0) {
                    if (relx < firstw
                        && (u8)(g_touch_info[g_active_player_slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT
                        && is_button_input_valid() != 0) {
                        s_back_button_selected = 0;
                    } else {
                        u8 touch_slot = g_active_player_slot;
                        if ((u8)(g_touch_info[touch_slot].x - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT
                            && (u8)(g_touch_info[touch_slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) {
                            s_back_button_selected = 1;
                        }
                    }
                    s_selected_menu_button = CONTROLS_ROW_OK_BACK;
                    set_controller_mode(s_selected_controller_mode);
                    s_ok_back_row_pressed = 1;
                    s_menu_highlight_delay = g_frame_step << 2;
                    dScStage_c::ps_update_ok_and_back_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    if (s_back_button_selected == 0) {
                        g_game_paused = GAME_PAUSE_CLOSING;
                        sound_play_bank2_2_d(NCS_SE_MGH_KEY_DECIDE);
                        return;
                    }
                    sound_play_bank2_2_d(NCS_SE_SYS_KEY_BACK);
                    if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE) {
                        s_next_pause_state = PAUSE_STATE_CASTLE_INIT;
                    } else {
                        s_next_pause_state = PAUSE_STATE_COURSE_INIT;
                    }
                    return;
                }
                s_last_small_button = 0;
                return;
            }
        }
        case PAUSE_STATE_OPTIONS_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x8000,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            s_next_pause_state = PAUSE_STATE_OPTIONS;
            s_selected_sound_mode = get_sound_mode();
            s_selected_backlight_button = g_backlight_enabled ^ 1;
            s_selected_hidden_setting = g_options_hidden_setting;
            s_pressed_pause_arrow = 0;
            DialogMessage::display_options_menu_text(s_selected_sound_mode + MSG_SOUND_MODES);
            s_num_menu_buttons = OPTIONS_NUM_ROWS;
            s_selected_menu_button = 0;
            dScStage_c::ps_update_options_menu();
            s_back_button_selected = 0;
            s_ok_back_row_pressed = 0;
            dScStage_c::ps_update_ok_and_back_buttons(1);
            if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE) {
                g_main_screen_layers &= ~DISPLAY_LAYER_BG1;
            } else {
                g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
            }
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            return;
        }
        case PAUSE_STATE_OPTIONS: {
            u8 slot;
            u8 ty;
            u8 tx;
            u8 relx;
            u8 firstw;
            if (g_touch_info[g_active_player_slot].held == 0) {
                if (is_button_input_valid() == 0)
                    return;
            }
            if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                slot = g_active_player_slot;
                firstw = OPTIONS_OK_WIDTH_ES;
                tx = g_touch_info[slot].x;
                relx = (tx - OPTIONS_OK_X_ES);
            } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                slot = g_active_player_slot;
                firstw = OPTIONS_OK_WIDTH_DE;
                tx = g_touch_info[slot].x;
                relx = (tx - OPTIONS_OK_X_DE);
            } else {
                slot = g_active_player_slot;
                firstw = OPTIONS_OK_WIDTH;
                tx = g_touch_info[slot].x;
                relx = (tx - OPTIONS_OK_X);
            }
            if ((u8)(tx - 0x5a) < 0x14) {
                ty = g_touch_info[slot].y;
                if ((u8)(ty - 46) < 20) {
                    if ((u8)(tx - 0x5c) >= 0x10)
                        return;
                    if ((u8)(ty - 0x30) >= 0x10)
                        return;
                    if (s_last_small_button == OPTIONS_LAST_SOUND_LEFT) {
                        int t = 0;
                        if (g_touch_info[slot].held != 0) {
                            if (g_touch_info[slot].edge != 0)
                                t = 1;
                        }
                        if (t == 0)
                            return;
                    }
                    s_last_small_button = OPTIONS_LAST_SOUND_LEFT;
                    s_selected_sound_mode = s_selected_sound_mode - 1;
                    if (s_selected_sound_mode == (u8)-1)
                        s_selected_sound_mode = NUM_SOUND_MODES - 1;
                    s_pressed_pause_arrow = OPTIONS_ARROW_LEFT;
                    s_pause_arrow_press_timer = g_frame_step * PAUSE_ARROW_PRESS_FRAMES;
                    s_selected_menu_button = OPTIONS_ROW_SOUND;
                    DialogMessage::display_options_menu_text(s_selected_sound_mode + MSG_SOUND_MODES);
                    s_sound_box_flash_timer = OPTIONS_SOUND_BOX_FLASH_FRAMES;
                    dScStage_c::ps_update_options_menu();
                    set_sound_mode(s_selected_sound_mode);
                    sound_play_bank2_2_d(NCS_SE_SYS_OPTION_SOUNDMODE);
                    if ((u8)(g_touch_info[g_active_player_slot].x - 92) < 16)
                        return;
                    return;
                }
            }
            {
                u8 ty2;
                int t6;
                int tmpv;
                if (((u8)(tx - 234) < 20 && (u8)((ty2 = g_touch_info[slot].y) - 46) < 20)
                    || ((u8)(tmpv = tx - 110) < 124 && (u8)((ty2 = g_touch_info[slot].y) - 38) < 36)
                    || ((u8)(t6 = tx - 6) < 60 && (u8)((ty2 = g_touch_info[slot].y) - 38) < 36)) {
                    if (!((u8)(tx - 0xec) < 0x10 && (u8)(ty2 - 0x30) < 0x10)
                        && !((u8)(tx - 0x70) < 0x78 && (u8)(ty2 - 40) < 32)
                        && ((u8)(tx - 8) >= 0x38 || (u8)(ty2 - 0x28) >= 0x20))
                        return;
                    if (s_last_small_button == OPTIONS_LAST_SOUND_RIGHT) {
                        int t = 0;
                        if (g_touch_info[slot].held != 0) {
                            if (g_touch_info[slot].edge != 0)
                                t = 1;
                        }
                        if (t == 0)
                            return;
                    }
                    s_last_small_button = OPTIONS_LAST_SOUND_RIGHT;
                    s_selected_sound_mode = s_selected_sound_mode + 1;
                    if (s_selected_sound_mode == NUM_SOUND_MODES)
                        s_selected_sound_mode = 0;
                    s_pressed_pause_arrow = OPTIONS_ARROW_RIGHT;
                    s_pause_arrow_press_timer = g_frame_step * PAUSE_ARROW_PRESS_FRAMES;
                    s_selected_menu_button = OPTIONS_ROW_SOUND;
                    set_sound_mode(s_selected_sound_mode);
                    sound_play_bank2_2_d(NCS_SE_SYS_OPTION_SOUNDMODE);
                    s_sound_box_flash_timer = OPTIONS_SOUND_BOX_FLASH_FRAMES;
                    dScStage_c::ps_update_options_menu();
                    DialogMessage::display_options_menu_text(s_selected_sound_mode + MSG_SOUND_MODES);
                    {
                        u8 s3 = g_active_player_slot;
                        u8 x3 = g_touch_info[s3].x;
                        if ((u8)(x3 - 0xec) < 0x10) {
                            if ((u8)(g_touch_info[s3].y - 40) < 16)
                                return;
                        }
                        if ((u8)(x3 - 0x70) < 0x78) {
                            if ((u8)(g_touch_info[s3].y - 32) < 32)
                                return;
                        }
                        if ((u8)(x3 - 8) < 0x38)
                            return;
                        return;
                    }
                }
                if ((u8)tmpv < 0x3c) {
                    u8 touch_y = g_touch_info[slot].y;
                    if ((u8)(touch_y - 0x56) < 0x24) {
                        tmpv = tx - 0x70;
                        if ((u8)tmpv >= OPTIONS_BACKLIGHT_BUTTON_WIDTH)
                            return;
                        tmpv = touch_y - 0x58;
                        if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                            return;
                        if (s_last_small_button == OPTIONS_LAST_BACKLIGHT_ON) {
                            int t = 0;
                            if (g_touch_info[slot].held != 0) {
                                if (g_touch_info[slot].edge != 0)
                                    t = 1;
                            }
                            if (t == 0)
                                return;
                        }
                        s_last_small_button = OPTIONS_LAST_BACKLIGHT_ON;
                        if (s_selected_backlight_button != 0) {
                            sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACKLIGHT);
                            turn_backlight_on();
                        } else {
                            s_backlight_flash_timer = g_frame_step << 2;
                            sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BL_NOCHG);
                        }
                        s_selected_backlight_button = 0;
                        s_selected_menu_button = OPTIONS_ROW_BACKLIGHT;
                        dScStage_c::ps_update_options_menu();
                        if ((u8)(g_touch_info[g_active_player_slot].x - 112) < 56)
                            return;
                        return;
                    }
                }
                if ((u8)(tx - 0xae) < 0x3c) {
                    u8 ty3 = g_touch_info[slot].y;
                    if ((u8)(ty3 - 0x56) < 0x24) {
                        tmpv = tx - 0xb0;
                        if ((u8)tmpv >= OPTIONS_BACKLIGHT_BUTTON_WIDTH)
                            return;
                        tmpv = ty3 - 0x58;
                        if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                            return;
                        if (s_last_small_button == OPTIONS_LAST_BACKLIGHT_OFF) {
                            int t = 0;
                            if (g_touch_info[slot].held != 0) {
                                if (g_touch_info[slot].edge != 0)
                                    t = 1;
                            }
                            if (t == 0)
                                return;
                        }
                        s_last_small_button = OPTIONS_LAST_BACKLIGHT_OFF;
                        if (s_selected_backlight_button == 0) {
                            sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACKLIGHT);
                            turn_backlight_off();
                        } else {
                            s_backlight_flash_timer = g_frame_step << 2;
                            sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BL_NOCHG);
                        }
                        s_selected_backlight_button = 1;
                        s_selected_menu_button = OPTIONS_ROW_BACKLIGHT;
                        dScStage_c::ps_update_options_menu();
                        if ((u8)(g_touch_info[g_active_player_slot].x - 176) < 56)
                            return;
                        return;
                    }
                }
                if ((u8)t6 < 0x4c) {
                    u8 ty4 = g_touch_info[slot].y;
                    if ((u8)(ty4 - 0x56) < 0x24) {
                        tmpv = tx - 8;
                        if ((u8)tmpv >= OPTIONS_BACKLIGHT_FLIP_WIDTH)
                            return;
                        tmpv = ty4 - 0x58;
                        if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                            return;
                        if (s_last_small_button == OPTIONS_LAST_BACKLIGHT_FLIP) {
                            int t = 0;
                            if (g_touch_info[slot].held != 0) {
                                if (g_touch_info[slot].edge != 0)
                                    t = 1;
                            }
                            if (t == 0)
                                return;
                        }
                        s_last_small_button = OPTIONS_LAST_BACKLIGHT_FLIP;
                        if (s_selected_menu_button != OPTIONS_ROW_BACKLIGHT) {
                            s_selected_menu_button = OPTIONS_ROW_BACKLIGHT;
                            dScStage_c::ps_update_options_menu();
                        }
                        s_selected_backlight_button = s_selected_backlight_button ^ 1;
                        if (s_selected_backlight_button == 0) {
                            turn_backlight_on();
                        } else {
                            turn_backlight_off();
                        }
                        s_backlight_flash_timer = g_frame_step << 2;
                        dScStage_c::ps_update_options_menu();
                        sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACKLIGHT);
                        return;
                    }
                }
                {
                    int t = 0;
                    if (g_touch_info[slot].held != 0) {
                        if (g_touch_info[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0
                        || !((relx < firstw
                              && (u8)(g_touch_info[slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT)
                             || ((u8)(tx - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT
                                 && (u8)(g_touch_info[slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT))) {
                        if (is_button_input_valid() == 0)
                            return;
                    }
                    if ((relx < firstw
                         && (u8)(g_touch_info[g_active_player_slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT)
                        || is_button_input_valid() != 0) {
                        s_back_button_selected = 0;
                    } else {
                        u8 s4 = g_active_player_slot;
                        if ((u8)(g_touch_info[s4].x - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT
                            && (u8)(g_touch_info[s4].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) {
                            s_back_button_selected = 1;
                        }
                    }
                    s_selected_menu_button = OPTIONS_ROW_OK_BACK;
                    s_menu_wait_timer = g_frame_step << 3;
                    dScStage_c::ps_update_options_menu();
                    s_ok_back_row_pressed = 1;
                    s_menu_highlight_delay = g_frame_step << 2;
                    dScStage_c::ps_update_ok_and_back_buttons(0);
                    if (s_back_button_selected == 0) {
                        set_sound_mode(s_selected_sound_mode);
                        if (s_selected_hidden_setting != 0) {
                            g_options_hidden_setting = 1;
                        } else {
                            g_options_hidden_setting = 0;
                        }
                        g_game_paused = GAME_PAUSE_CLOSING;
                        sound_play_bank2_2_d(NCS_SE_MGH_KEY_DECIDE);
                        return;
                    }
                    sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACK);
                    if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE) {
                        s_next_pause_state = PAUSE_STATE_CASTLE_INIT;
                    } else {
                        s_next_pause_state = PAUSE_STATE_COURSE_INIT;
                    }
                    return;
                }
            }
        }
        case PAUSE_STATE_NO_MENU: {
            if (is_button_input_valid() == 0)
                return;
            s_menu_highlight_delay = g_frame_step << 2;
            g_game_paused = GAME_PAUSE_CLOSING;
            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
            return;
        }
        case PAUSE_STATE_QUIT_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x6800,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            DialogMessage::display_save_menu_text(MSG_QUIT_MENU);
            s_menu_button_tile_offsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
            s_menu_button_tile_offsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
            s_menu_button_tile_offsets[QUIT_BUTTON_DONT_SAVE]
                    = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, QUIT_BUTTON_DONT_SAVE);
            s_num_menu_buttons = QUIT_NUM_BUTTONS;
            s_selected_menu_button = 0;
            dScStage_c::update_menu_buttons(1);
            set_sub_bg0_offset(0, 0);
            set_sub_bg1_offset(0, 0);
            s_next_pause_state = PAUSE_STATE_QUIT;
            return;
        }
        case PAUSE_STATE_QUIT: {
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == QUIT_BUTTON_CONTINUE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == QUIT_BUTTON_CONTINUE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = QUIT_BUTTON_CONTINUE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    g_game_paused = GAME_PAUSE_CLOSING;
                    sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                     && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT)
                    || (s_selected_menu_button == QUIT_BUTTON_SAVE && is_button_input_valid() != 0)) {
                    if (s_selected_menu_button == QUIT_BUTTON_SAVE)
                        s_menu_highlight_delay = g_frame_step << 2;
                    s_selected_menu_button = QUIT_BUTTON_SAVE;
                    dScStage_c::update_menu_buttons(0);
                    s_menu_wait_timer = g_frame_step << 3;
                    s_next_pause_state = PAUSE_STATE_SAVE_INIT;
                    sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITH_SAVE);
                    if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                        return;
                    return;
                }
            }
            {
                u8 slot = g_active_player_slot;
                if (!((u8)(g_touch_info[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH
                      && (u8)(g_touch_info[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, QUIT_BUTTON_DONT_SAVE))
                              < MENU_BUTTON_HEIGHT)
                    && (s_selected_menu_button != QUIT_BUTTON_DONT_SAVE || is_button_input_valid() == 0))
                    return;
                if (s_selected_menu_button == QUIT_BUTTON_DONT_SAVE)
                    s_menu_highlight_delay = g_frame_step << 2;
                s_selected_menu_button = QUIT_BUTTON_DONT_SAVE;
                dScStage_c::update_menu_buttons(0);
                s_menu_wait_timer = g_frame_step << 3;
                s_next_pause_state = PAUSE_STATE_DONT_SAVE_INIT;
                sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITHOUT_SAVE);
                if ((u8)(g_touch_info[g_active_player_slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        case PAUSE_STATE_SAVE_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x7000,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            s_next_pause_state = PAUSE_STATE_SAVING;
            DialogMessage::display_save_status_text(MSG_SAVING);
            g_main_screen_layers &= ~DISPLAY_LAYER_BG1;
            s_save_menu_timer = SAVE_STATUS_FRAMES;
            return;
        }
        case PAUSE_STATE_SAVING: {
            if (s_save_menu_timer == 0)
                return;
            if (s_save_menu_timer == SAVE_STATUS_FRAMES)
                SaveImage::save_current_file();
            if (s_save_menu_timer == SAVE_STATUS_FRAMES / 2)
                DialogMessage::display_save_status_text(MSG_SAVED);
            s_save_menu_timer = s_save_menu_timer - g_frame_step;
            if (s_save_menu_timer != 0)
                return;
            if (s_selected_menu_button != QUIT_BUTTON_SAVE) {
                g_game_paused = GAME_PAUSE_CLOSING;
                return;
            }
            dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
            s_stop_music_during_fade = 1;
            dScStage_c::ps_cleanup();
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
            g_actor_update_mask = g_next_actor_update_mask;
            Audio::stop_loaded_music_layer1(MUSIC_QUIT_FADE_FRAMES);
            return;
        }
        case PAUSE_STATE_DONT_SAVE_INIT: {
            G2S_SetBG1Control(
                    GX_BG_SCRSIZE_TEXT_256x256,
                    GX_BG_COLORMODE_16,
                    GX_BG_SCRBASE_0x8800,
                    GX_BG_CHARBASE_0x00000,
                    GX_BG_EXTPLTT_01
            );
            s_next_pause_state = PAUSE_STATE_DONT_SAVE;
            DialogMessage::display_dont_save_text(MSG_DONT_SAVE);
            s_selected_menu_button = DONT_SAVE_BUTTON_BACK;
            dScStage_c::ps_update_save_menu(1);
            return;
        }
        case PAUSE_STATE_DONT_SAVE: {
            {
                int touched = 0;
                u8 slot = g_active_player_slot;
                if (g_touch_info[slot].held != 0) {
                    if (g_touch_info[slot].edge != 0)
                        touched = 1;
                }
                if (!touched) {
                    if (is_button_input_valid() == 0)
                        return;
                }
            }
            {
                u8 slot;
                u8 tx;
                int rel;
                int rely;
                slot = g_active_player_slot;
                tx = g_touch_info[slot].x;
                rel = tx - DONT_SAVE_QUIT_X;
                if ((u8)rel < DONT_SAVE_BUTTON_WIDTH) {
                    rely = g_touch_info[slot].y - MENU_OK_BACK_Y;
                    if ((u8)rely < MENU_BUTTON_HEIGHT) {
                        if (s_selected_menu_button == DONT_SAVE_BUTTON_QUIT)
                            s_menu_highlight_delay = g_frame_step << 2;
                        if ((u8)rel < DONT_SAVE_BUTTON_WIDTH && (u8)rely < MENU_BUTTON_HEIGHT) {
                            s_menu_wait_timer = g_frame_step << 3;
                            s_next_pause_state = PAUSE_STATE_DONT_SAVE_DONE;
                            sound_play_bank2_2_d(NCS_SE_SYS_QUIT);
                        } else {
                            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_CURSOR_L);
                        }
                        s_selected_menu_button = DONT_SAVE_BUTTON_QUIT;
                        dScStage_c::ps_update_save_menu(0);
                        return;
                    }
                }
                {
                    rel = tx - DONT_SAVE_BACK_X;
                    if ((u8)rel >= DONT_SAVE_BUTTON_WIDTH)
                        return;
                    {
                        rely = g_touch_info[slot].y - MENU_OK_BACK_Y;
                        if ((u8)rely >= MENU_BUTTON_HEIGHT)
                            return;
                        if (s_selected_menu_button == DONT_SAVE_BUTTON_BACK)
                            s_menu_highlight_delay = g_frame_step << 2;
                        if ((u8)rel < DONT_SAVE_BUTTON_WIDTH && (u8)rely < MENU_BUTTON_HEIGHT) {
                            s_menu_wait_timer = g_frame_step << 3;
                            s_next_pause_state = PAUSE_STATE_DONT_SAVE_DONE;
                            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_OFF);
                        } else {
                            sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_CURSOR_R);
                        }
                        s_selected_menu_button = DONT_SAVE_BUTTON_BACK;
                        dScStage_c::ps_update_save_menu(0);
                        return;
                    }
                }
            }
        }
        case PAUSE_STATE_DONT_SAVE_DONE: {
            if (s_selected_menu_button != DONT_SAVE_BUTTON_QUIT) {
                g_game_paused = GAME_PAUSE_CLOSING;
                return;
            }
            dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
            s_stop_music_during_fade = 1;
            dScStage_c::ps_cleanup();
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
            g_actor_update_mask = g_next_actor_update_mask;
            return;
        }
        case PAUSE_STATE_EXIT_COURSE: {
            if (IsVsMode() && g_session_state == SESSION_NONE) {
                dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_FROM_COURSE, FADE_COLOR_BLACK);
                s_stop_music_during_fade = 1;
                dScStage_c::ps_cleanup();
                g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
                g_actor_update_mask = g_next_actor_update_mask;
                return;
            }
            load_level_no_return(SUBLEVEL_CASTLE_1F, 0, -1, LEVEL_RETURN_NONE);
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
            g_actor_update_mask = g_next_actor_update_mask;
            s_stop_music_during_fade = 1;
            g_game_paused = GAME_PAUSE_CLOSING;
            return;
        }
        default:
            return;
    }
}
#pragma opt_common_subs on

int can_local_player_pause(void)
{
    return g_players[g_local_player_id]->can_pause();
}

void dScStage_c::ps_init()
{
    int isVsMode;
    u8 special_pause_state;
    u8 main_layers;
    u8 sub_layers;
    int main_blend_targets;
    int sub_blend_targets;

    sub_layers = g_sub_screen_layers;
    if (sub_layers & DISPLAY_LAYER_BG2) {
        g_sub_screen_layers = sub_layers & ~DISPLAY_LAYER_BG2;
        sub_layers = g_sub_screen_layers;
        GXS_SetVisiblePlane(sub_layers);
    }

    special_pause_state = s_paused_with_select;
    main_layers = g_main_screen_layers;
    isVsMode = 0;

    s_pause_state = PAUSE_STATE_CASTLE_INIT;
    s_selected_menu_button = 0;
    s_pause_displayed_course = 0;
    s_pause_unused_flag = 0;
    s_course_arrows_hidden = 0;
    s_pause_arrow_press_timer = 0;
    s_menu_wait_timer = 0;
    s_ok_back_row_pressed = 0;
    s_pressed_pause_arrow = 0;
    s_backlight_flash_timer = 0;
    s_pause_input_lockout = PAUSE_INPUT_LOCKOUT_FRAMES;
    s_options_repaint_timer = 0;
    s_menu_highlight_delay = 0;
    s_back_button_selected = 0;
    s_stop_music_during_fade = 0;

    main_blend_targets = main_layers ^ DISPLAY_LAYER_OBJ;
    sub_blend_targets = sub_layers ^ DISPLAY_LAYER_OBJ;

    if (special_pause_state != 0) {
        s_next_pause_state = PAUSE_STATE_CONTROLS_INIT;
    } else {
        if (g_game_mode == GAME_MODE_VS)
            isVsMode = 1;
        if (isVsMode != 0 && g_session_state == SESSION_NONE) {
            s_next_pause_state = PAUSE_STATE_VS_INIT;
        } else {
            if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE)
                s_next_pause_state = PAUSE_STATE_CASTLE_INIT;
            else
                s_next_pause_state = PAUSE_STATE_COURSE_INIT;
        }
    }

    Audio::pause_music();
    G2_SetBlendBrightness(main_blend_targets | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
    G2S_SetBlendBrightness(sub_blend_targets | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
}

int is_actor_on_current_minimap(int actor)
{
    if (!is_castle_fall_cutscene_running()) {
        unsigned char saved = *&g_current_minimap_id;
        int r = get_minimap_id((dActor_c*)actor, -1);
        if (r == saved)
            return 1;
    }
    return 0;
}

extern "C" int is_button_input_valid(void)
{
    int mode;
    int val_value;

    if (((g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active) & 0xff) == 0
        && g_game_over_screen_active == 0 && g_vs_exit_screen_active == 0) {
        mode = g_save_block.file.controller_mode;
        if (mode == CONTROLLER_MODE_STANDARD) {
            val_value = g_pad_data_pressed[g_active_player_slot * 2];
            if (val_value & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START))
                return 1;
        }
        if (mode == CONTROLLER_MODE_TOUCH) {
            val_value = g_pad_data_pressed[g_active_player_slot * 2];
            if (val_value
                & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_BUTTON_X
                   | PAD_BUTTON_Y))
                return 1;
        }
        if (mode == CONTROLLER_MODE_DUAL_HAND) {
            val_value = g_pad_data_pressed[g_active_player_slot * 2];
            if (val_value
                & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_PLUS_KEY_MASK
                   | PAD_BUTTON_X | PAD_BUTTON_Y))
                return 1;
        }
        return 0;
    }
    val_value = g_pad_data_pressed[g_active_player_slot * 2];
    if (val_value & (PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        s_buzzer_sound_just_played = 0;
        return 1;
    }
    if (val_value & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        if (s_buzzer_sound_just_played == 0) {
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            s_buzzer_sound_just_played = 1;
        }
    } else {
        s_buzzer_sound_just_played = 0;
    }
    return 0;
}

int dScStage_c::graphCallback_c::graph_callback2()
{
    G2S_SetBG3Affine(&matrix, origin_x, origin_y, target_x, target_y);
    return 1;
}

int dScStage_c::graphCallback_c::graph_callback1()
{
    ParticleFx::render_all();
    return 1;
}

void update_minimap(MinimapDesc* desc, u32 a, u32 b, u32 c, u32 d)
{
    *(MinimapDesc*)(&s_stage_graph_callback.matrix) = *desc;
    s_stage_graph_callback.origin_x = a;
    s_stage_graph_callback.origin_y = b;
    s_stage_graph_callback.target_x = c;
    s_stage_graph_callback.target_y = d;
}

void start_entrance_fader_wipe(int index)
{
    dFdWipe_c* f = &s_wipes[index];
    dScene_c::set_faders(f);
    f->set_to_end();
}

void start_exit_character_wipe(void)
{
    start_exit_fader_wipe(s_character_exit_wipes[g_save_block.file.m_character]);
}

extern "C" void start_exit_fader_wipe(int index)
{
    dFdWipe_c* f = &s_wipes[index];
    dScene_c::set_faders(f);
    f->set_to_start();
}

extern "C" void release_transition_fader_if_idle(void)
{
    dFdBrightness_c* o = g_scene_fader;
    if (o->is_between_start_and_end() == 0) {
        g_transition_fader = 0;
        G2_BlendNone();
    }
}

struct WipeFader {
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void set_backward_time(int, int);
    virtual void set_forward_time(int, int);
    virtual void w5();
    virtual void w6();
    virtual void w7();
    virtual void set_to_end();
    virtual void set_to_start();
};
extern "C" void open_circle_wipe(void)
{
    if (g_scene_fader->is_between_start_and_end() != 0)
        return;
    dFdWipe_c* wipe = s_wipes + WIPE_CIRCLE;
    WipeFader* o2 = (WipeFader*)wipe;
    g_transition_fader = wipe;
    o2->set_to_end();
    o2->set_backward_time(CIRCLE_WIPE_FRAMES, 0);
}

void close_circle_wipe(void)
{
    if (g_scene_fader->is_between_start_and_end() != 0)
        return;
    dFdWipe_c* wipe = s_wipes + WIPE_CIRCLE;
    WipeFader* o2 = (WipeFader*)wipe;
    g_transition_fader = wipe;
    o2->set_to_start();
    o2->set_forward_time(CIRCLE_WIPE_FRAMES, 0);
}

extern "C" void end_cannon_view_wipe(void)
{
    if (g_transition_fader == s_wipes + WIPE_CIRCLE) {
        g_transition_fader = 0;
        G2_BlendNone();
    }
    g_in_cannon_view = 0;
}

typedef struct WipeEntry {
    u32 pad0;
    u32 curr_interp;
    u32 speed;
} WipeEntry;

void start_cannon_view_wipe(void)
{
    WipeEntry* entry;
    dScene_c::set_and_stop_color_fader();
    dFdWipe_c* wipe = s_wipes + WIPE_CIRCLE;
    entry = (WipeEntry*)wipe;
    g_transition_fader = wipe;
    entry->curr_interp = CANNON_WIPE_START_INTERP;
    entry->speed = 0;
    g_in_cannon_view = 1;
}

void enter_big_boos_haunt(void)
{
    load_level(SUBLEVEL_TERESA_HOUSE, 0, 0, LEVEL_RETURN_NONE, 0);
}

extern "C" void kill_player(void)
{
    if (g_num_lives != 0)
        set_next_level(LEVEL_RETURN_DEATH);
    else
        dScene_c::start_scene_fade(PROFILE_GAME_OVER, 0, FADE_COLOR_BLACK);
    start_exit_fader_wipe(WIPE_KOOPA);
    sound_play_bank2_2_d(NCS_SE_SYS_KUPPA_LAUGH);
}

void hit_death_plane(int return_state)
{
    if (g_num_lives != 0 || return_state == LEVEL_RETURN_NONE)
        set_next_level(return_state);
    else
        dScene_c::start_scene_fade(PROFILE_GAME_OVER, 0, FADE_COLOR_BLACK);
    start_exit_fader_wipe(WIPE_CIRCLE);
}

void exit_level(void)
{
    set_next_level(LEVEL_RETURN_EXIT);
    start_exit_character_wipe();
}

void set_next_level(int return_state)
{
    int v = g_current_sublevel;
    unsigned int i;
    struct LevelReturnEntry* p;

    if (v == SUBLEVEL_RAINBOW_MARIO) {
        if (return_state != LEVEL_RETURN_EXIT) {
            g_return_sublevel = SUBLEVEL_MAIN_CASTLE;
            g_return_entrance_id = RAINBOW_MARIO_RETURN_ENTRANCE;
        }
    } else {
        p = s_level_return_table;
        for (i = 0; i < NUM_LEVEL_RETURN_ENTRIES; i++) {
            if (v == p->level) {
                g_return_sublevel = p->return_level;
                g_return_entrance_id = p->entrance;
                break;
            }
            p++;
        }
    }

    if (g_return_sublevel < 0 || sublevel_to_level(v) == COURSE_CASTLE) {
        g_next_sublevel = SUBLEVEL_MAIN_CASTLE;
        s_next_entrance_id = CASTLE_FALLBACK_ENTRANCE;
    } else {
        g_next_sublevel = g_return_sublevel;
        s_next_entrance_id = g_return_entrance_id;
    }

    g_return_sublevel = -1;
    g_next_star_id = g_current_star_id;
    set_next_star();
    s_return_state = return_state;
}

void set_next_star(void)
{
    int level = sublevel_to_level(g_next_sublevel);
    if (g_next_star_id == 1)
        return;
    if (IsVsMode())
        return;
    if (level != -1) {
        if (level <= COURSE_RAINBOW_CRUISE)
            return;
        if (level == COURSE_EX_LUIGI)
            return;
    }
    g_next_star_id = 1;
}

extern "C" void death_table_clear_bit(s32 id)
{
    if (id < 0)
        return;
    s32 level = get_level_part(g_current_sublevel);
    u32* table = s_actor_death_table[level];
    u32 bit_mask = ~(1u << (id & 0x1f));
    s32 word = id >> 5;
    table[word] = table[word] & bit_mask;
}

void death_table_set_bit(s32 id)
{
    if (id < 0)
        return;
    s32 level = get_level_part(g_current_sublevel);
    u32* table = s_actor_death_table[level];
    s32 word = id >> 5;
    u32 val_value = table[word];
    u32 bit_mask = 1u << (id & DEATH_TABLE_BIT_MASK);
    table[word] = val_value | bit_mask;
}

u32 death_table_get_bit(s32 id)
{
    if (id < 0)
        return 0;
    s32 level = get_level_part(g_current_sublevel);
    u32* table = s_actor_death_table[level];
    s32 word = id >> 5;
    s32 bit = id & DEATH_TABLE_BIT_MASK;
    u32 bit_mask = 1u << bit;
    return table[word] & bit_mask;
}

namespace Event {
s32 clear_bit(u32 bit)
{
    return s_event_flags &= ~(1 << bit);
}

void set_bit(u32 bit)
{
    s_event_flags |= 1 << bit;
}

s32 get_bit(u32 bit)
{
    return s_event_flags & (1 << bit);
}
}

void dScStage_c::render_vs_mode_new_star()
{
    u16 timer = s_vs_new_star_timer;
    if (timer == 0)
        return;
    if (g_game_over_screen_active != 0)
        return;
    s_vs_new_star_timer = timer - g_frame_step;
    if (s_vs_new_star_timer % VS_NEW_STAR_BLINK_PERIOD >= VS_NEW_STAR_BLINK_OFF_FRAMES) {
        if (get_owner_language() == OS_LANGUAGE_SPANISH)
            g_oam::render(
                    0,
                    &g_oam::g_vs_new_star_appeared_es,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
            g_oam::render(
                    0,
                    &g_oam::g_vs_new_star_appeared_it,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_GERMAN)
            g_oam::render(
                    0,
                    &g_oam::g_vs_new_star_appeared_de,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_FRENCH)
            g_oam::render(
                    0,
                    &g_oam::g_vs_new_star_appeared_fr,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else
            g_oam::render(
                    0,
                    &g_oam::g_vs_new_star_appeared,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        if (s_vs_new_star_sound_played != 0)
            return;
        sound_play_bank2_2_d(NCS_SE_SYS_ATTENTION);
        s_vs_new_star_sound_played = 1;
        return;
    }
    s_vs_new_star_sound_played = 0;
}

extern "C" void show_vs_new_star_banner(void)
{
    if (g_vs_countdown_number != 0)
        return;
    s_vs_new_star_timer = VS_NEW_STAR_BANNER_FRAMES;
    s_vs_new_star_sound_played = 0;
}

void dScStage_c::render_vs_mode_countdown()
{
    int count = 0;
    int i;
    for (i = 0; i < NUM_PLAYERS_MAX; i++) {
        if (g_players[i]) {
            if (is_level_entry_done(g_players[i]) == 1)
                count++;
        }
    }
    if ((g_scene_fader)->is_at_start() == 0)
        return;
    if (count < g_session_player_count)
        return;
    if (g_vs_countdown_number != 0) {
        if (get_owner_language() == OS_LANGUAGE_SPANISH)
            g_oam::render(
                    0,
                    &g_oam::g_vs_get_the_star_es,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
            g_oam::render(
                    0,
                    &g_oam::g_vs_get_the_star_it,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_GERMAN)
            g_oam::render(
                    0,
                    &g_oam::g_vs_get_the_star_de,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else if (get_owner_language() == OS_LANGUAGE_FRENCH)
            g_oam::render(
                    0,
                    &g_oam::g_vs_get_the_star_fr,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        else
            g_oam::render(
                    0,
                    &g_oam::g_vs_get_the_star,
                    STAGE_SCREEN_CENTER_X,
                    VS_BANNER_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        g_oam::render(
                0,
                g_oam::g_vs_red_numbers[VS_COUNTDOWN_START - g_vs_countdown_number],
                STAGE_SCREEN_CENTER_X,
                VS_COUNTDOWN_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        return;
    }
    if (s_vs_countdown_timer == 0)
        return;
    if (get_owner_language() == OS_LANGUAGE_SPANISH)
        g_oam::render(
                0,
                &g_oam::g_vs_go_es,
                STAGE_SCREEN_CENTER_X,
                VS_COUNTDOWN_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
        g_oam::render(
                0,
                &g_oam::g_vs_go_it,
                STAGE_SCREEN_CENTER_X,
                VS_COUNTDOWN_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    else if (get_owner_language() == OS_LANGUAGE_GERMAN)
        g_oam::render(
                0,
                &g_oam::g_vs_go_de,
                STAGE_SCREEN_CENTER_X,
                VS_COUNTDOWN_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    else if (get_owner_language() == OS_LANGUAGE_FRENCH)
        g_oam::render(
                0,
                &g_oam::g_vs_go_fr,
                STAGE_SCREEN_CENTER_X,
                VS_COUNTDOWN_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    else
        g_oam::render(
                0, &g_oam::g_vs_go, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
        );
}

extern "C" s32 num_vs_stars_obtained(void)
{
    int i = 1;
    signed char sum = g_num_stage_stars[0];
    signed char* p;
    if (i >= g_num_players)
        return sum;
    p = &g_num_stage_stars_of_player1;
    do {
        sum = (sum + *p);
        i++;
        p++;
    } while (i < g_num_players);
    return sum;
}

void give_vs_stars(int idx, int delta)
{
    g_num_stage_stars[idx] += delta;
}

int dScStage_c::is_pause_disabled()
{
    daPly_c* p = g_players[0];
    if (p != 0 && p->has_control() == 0)
        return 1;
    return 0;
}

void clear_spike_bomb(int idx)
{
    if (idx < 0)
        return;
    if (idx < MAX_SPIKE_BOMBS)
        g_spike_bombs[idx] = 0;
}

extern "C" int add_spike_bomb(dActor_c* p)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (g_spike_bombs[i] == 0) {
            g_spike_bombs[i] = p;
            return i;
        }
    }
    return -1;
}

void set_star_marker(int i, dActor_c* actor, int marker_type)
{
    g_star_markers[i] = actor;
    g_star_marker_types[i] = marker_type;
}

extern "C" void open_cannon_in_cur_level(void)
{
    open_cannon_in_level(g_current_sublevel);
}

extern "C" int is_cannon_open_in_cur_level(void)
{
    return is_cannon_open_in_level(g_current_sublevel);
}

void collect_star_in_cur_level(s32 star_id)
{
    collect_star_in_level(g_current_sublevel, star_id);
}

s32 is_star_collected_in_cur_level(s32 star_id)
{
    return is_star_collected_in_level(g_current_sublevel, star_id);
}

signed char num_red_coins(void)
{
    int i = 1;
    signed char sum = g_num_red_coins[0];
    signed char* p;
    if (i >= g_num_players)
        return sum;
    p = &g_num_red_coins_of_player1;
    do {
        sum = (sum + *p);
        i++;
        p++;
    } while (i < g_num_players);
    return sum;
}

int give_red_coins(int i, int amt)
{
    signed char* p = &g_num_red_coins[i];
    g_num_red_coins[i] = (g_num_red_coins[i] + amt);
    int v = g_num_red_coins[i];
    if (v > MAX_NUM_RED_COINS) {
        v = MAX_NUM_RED_COINS;
        *p = v;
        return v;
    }
    if (v < 0) {
        v = 0;
        *p = v;
        return v;
    }
    return v;
}

short num_coins(void)
{
    int i = 1;
    int n = g_num_players;
    short* p = g_num_coins;
    short sum = p[0];
    if (n <= 1)
        return sum;
    do {
        sum = sum + p[i];
        i++;
    } while (i < n);
    return sum;
}

void give_coins(int idx, int amount)
{
    short* p = g_num_coins;
    short cur = p[idx];
    short v = cur + amount;
    p[idx] = v;
    v = p[idx];
    if (v > MAX_NUM_COINS) {
        p[idx] = MAX_NUM_COINS;
    } else if (v < 0) {
        p[idx] = 0;
    }
    spawn_hundred_coin_star((char*)g_players[idx]);
}

extern "C" int give_health(int idx, int amt)
{
    int v;
    g_player_health[idx] += amt;
    v = g_player_health[idx];
    if (v > PLAYER_HEALTH_FULL) {
        v = PLAYER_HEALTH_FULL;
        g_player_health[idx] = v;
        return v;
    }
    if (v < 0) {
        v = 0;
        g_player_health[idx] = v;
    }
    return v;
}

extern "C" void set_level_height_bounds(int min_y, int max_y)
{
    g_level_min_y = min_y;
    g_level_max_y = max_y;
    g_level_min_y -= 100 * FX32_ONE;
    g_level_max_y += 100 * FX32_ONE;
}

void init_controller_mode(int idx, u8 val_value)
{
    g_controller_inputs[idx].mode = val_value;
    if (idx == g_active_player_slot)
        g_save_block.file.controller_mode = val_value;
}

void set_controller_mode(unsigned char mode)
{
    g_controller_inputs[g_active_player_slot].mode = mode;
    g_save_block.file.controller_mode = mode;
}

int claim_map_cap_icon_slot(int owner, unsigned char character)
{
    int i;
    for (i = 0; i < NUM_MAP_CAP_ICONS; i++) {
        if (g_map_cap_icon_owners[i] == 0) {
            g_map_cap_icon_owners[i] = owner;
            g_map_cap_icon_characters[i] = character;
            return i;
        }
    }
    return -1;
}

int dScStage_c::get_skybox_id()
{
    unsigned int* p = (unsigned int*)s_level_info;
    return (p[LEVEL_INFO_SKYBOX_WORD] >> LEVEL_INFO_SKYBOX_SHIFT) & LEVEL_INFO_SKYBOX_MASK;
}

int get_level_minimap_scale(void)
{
    return s_level_info->minimap_scale;
}

int get_minimap_palette_file(void)
{
    return s_level_info->minimap_palette_file;
}

int get_minimap_tiles_file(void)
{
    return s_level_info->minimap_tiles_file;
}

struct MinimapChangeNode {
    int height;
    s8 minimap_id;
    char pad5[3];
    struct MinimapChangeNode* prev;
    struct MinimapChangeNode* next;
};

void load_minimap_change_object(int idx, fx32 val_value, s8 h)
{
    struct MinimapChangeNode* normal_len = (MinimapChangeNode*)::operator new(sizeof(MinimapChangeNode));
    StageAreaInfo* e = &s_stage_areas[idx];
    struct MinimapChangeNode* cur = (MinimapChangeNode*)e->m_block_list;
    struct MinimapChangeNode* prev = cur;
    if (cur != 0) {
        for (;;) {
            prev = cur;
            if (val_value > cur->height)
                break;
            cur = cur->next;
            if (cur == 0)
                break;
        }
    }
    normal_len->next = prev;
    if (prev == 0) {
        normal_len->prev = 0;
    } else {
        normal_len->prev = prev->prev;
        prev->prev = normal_len;
    }
    if (normal_len->prev == 0)
        e->m_block_list = normal_len;
    {
        int hh = h;
        normal_len->height = val_value;
        if (hh == MINIMAP_ID_UNSET_RAW)
            hh = -1;
        normal_len->minimap_id = hh;
    }
}

void hide_area(int idx)
{
    s_stage_areas[idx].m_showing = 0;
}

void show_area(int idx)
{
    s_stage_areas[idx].m_showing = 1;
}

unsigned char is_area_showing(int idx)
{
    return s_stage_areas[idx].m_showing;
}

extern "C" void change_area(int areaID)
{
    if (g_current_area_id >= 0)
        hide_area(g_current_area_id);
    g_current_area_id = areaID;
    show_area(areaID);
}

extern "C" void give_lives(int delta)
{
    int v = g_num_lives + delta;
    if (v < 0)
        v = 0;
    else if (v > MAX_NUM_LIVES)
        v = MAX_NUM_LIVES;
    g_num_lives = v;
}

void load_level(int level_id, u32 entrance_id, int star_id, u32 load_mode, s8 return_entrance_id)
{
    int cur;
    int chk;

    if (g_next_sublevel < 0) {
        dScene_c::set_and_stop_color_fader();
        g_scene_color_fader.color = 0;
    }
    g_next_sublevel = level_id;
    s_next_entrance_id = entrance_id;
    if (star_id < 0)
        g_next_star_id = g_current_star_id;
    else
        g_next_star_id = star_id;
    set_next_star();
    s_return_state = load_mode;
    if (return_entrance_id >= 0) {
        g_return_sublevel = g_current_sublevel;
        g_return_entrance_id = return_entrance_id;
        chk = g_checkpoint_sublevel;
        if (chk < 0)
            return;
        cur = sublevel_to_level(g_next_sublevel);
        chk = sublevel_to_level(chk);
        if (cur != chk) {
            g_checkpoint_sublevel = -1;
            return;
        }
        g_next_sublevel = g_checkpoint_sublevel;
        s_next_entrance_id = s_checkpoint_entrance_id;
        g_next_star_id = s_checkpoint_star_id;
    } else {
        cur = sublevel_to_level(g_current_sublevel);
        if (g_return_sublevel >= 0
            && (cur == COURSE_FIRE_LAND || cur == COURSE_DESERT_LAND || cur == COURSE_HIGH_MT)) {
            g_checkpoint_sublevel = g_next_sublevel;
            s_checkpoint_entrance_id = s_next_entrance_id;
            s_checkpoint_star_id = g_next_star_id;
        } else {
            g_checkpoint_sublevel = -1;
        }
    }
}

extern "C" void load_level_no_return(int level_id, u32 entrance_id, u32 star_id, u32 load_mode)
{
    load_level(level_id, entrance_id, star_id, load_mode, -1);
    g_return_sublevel = -1;
    g_checkpoint_sublevel = -1;
}

extern "C" void set_player_globals(void)
{
    g_num_lives = START_NUM_LIVES;
    s32 i = 0;
    do {
        u8 mode = g_save_block.file.controller_mode;
        g_player_health[i] = PLAYER_HEALTH_FULL;
        init_controller_mode(i, mode);
        i++;
    } while (i < NUM_PLAYERS_MAX);

    *(s8*)&g_star_select_picked_character = -1;
    g_carried_yoshi_egg_params = 0;
}

extern "C" void exit_minigame_menu(void)
{
    if (s_return_to_rec_room) {
        load_level_no_return(SUBLEVEL_PLAYROOM, PLAYROOM_REC_ROOM_ENTRANCE, 1, LEVEL_RETURN_NONE);
        g_current_sublevel = SUBLEVEL_BOMBHEI_MAP;
        dScene_c::start_scene_fade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
    } else {
        dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
    }
}

void start_minigame_menu(u8 return_to_rec_room)
{
    s_return_to_rec_room = return_to_rec_room;
    dScene_c::set_and_stop_color_fader();
    dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, FADE_COLOR_WHITE);
}

void prepare_vs_mode(void)
{
    g_game_mode = GAME_MODE_VS;
    set_player_globals();
    dScene_c::start_scene_fade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
    SaveImage::set_default_values(&g_save_block.file);
}

extern "C" void continue_after_game_over(void)
{
    start_file(SUBLEVEL_MAIN_CASTLE, 0);
}

extern "C" void start_file(s8 level_id, u8 entrance_id)
{
    g_game_mode = GAME_MODE_ADVENTURE;
    load_level_no_return(level_id, entrance_id, 1, LEVEL_RETURN_NONE);
    set_player_globals();
    g_player_characters[0] = g_save_block.file.m_character;
    set_num_players(1);
    g_last_course_sublevel = SUBLEVEL_BOMBHEI_MAP;
    g_collected_star_id = 0;
    dScene_c::start_scene_fade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
}

int start_with_far_camera(void)
{
    return (s_level_info->camera_flags & 1) != 0;
}

unsigned char get_star_camera_setting(int idx)
{
    return (g_star_camera_settings >> (idx * STAR_CAMERA_SETTING_BITS)) & STAR_CAMERA_SETTING_MASK;
}

int get_minimap_scale(int idx)
{
    if (idx >= 0) {
        if (idx < s_num_minimap_scale_objs)
            return s_minimap_scale_objs[idx];
    }
    return FX32_CONST(0.625);
}

void set_minimap_scale_objs(short* table, int count)
{
    s_minimap_scale_objs = table;
    s_num_minimap_scale_objs = count;
}

int get_minimap_id(dActor_c* actor, int arg)
{
    int idx = actor->m_area_id;
    StageAreaInfo* areas;
    int val_value;
    struct MinimapChangeNode* node;
    if (idx < 0)
        idx = g_current_area_id;
    areas = s_stage_areas;
    if (areas != 0) {
        node = (MinimapChangeNode*)areas[idx].m_block_list;
        if (node != 0) {
            val_value = actor->m_pos.y;
            while (node != 0) {
                int d = val_value - node->height;
                if (d > 0) {
                    if (arg >= 0 && d < FX32_CONST(200))
                        return arg;
                    break;
                }
                node = node->next;
            }
            if (node != 0)
                return node->minimap_id;
        }
    }
    return s_level_info->entries[idx].minimap_id;
}

void set_minimap_tile_objs(u16* table, int count)
{
    g_minimap_tile_objs = table;
    g_num_minimap_tile_objs = count;
}

void set_fog_objs(char* table, int count)
{
    s_fog_objs = table;
    s_num_fog_objs = count;
}

struct ObjTeleport {
    int a;
    int b;
};
struct ObjTeleport* get_teleport_dest_obj(int i)
{
    return (ObjTeleport*)s_teleport_dest_objs + i;
}

void set_teleport_dest_objs(void* table, int count)
{
    s_teleport_dest_objs = table;
    s_num_teleport_dest_objs = count;
}

struct ViewObj {
    unsigned char d[0xe];
};
struct ViewObj* get_view_obj(int idx)
{
    return &((ViewObj*)s_view_objs)[idx];
}

void set_view_objs(void* table, int count)
{
    s_view_objs = table;
    g_num_view_objs = count;
}

void LVLOverlay::CourseObject::set_entrance_objs(int count)
{
    s_entrance_objs = this;
    s_num_entrance_objs = count;
}

void dScStage_c::load_skybox()
{
    u32 skybox_id = get_skybox_id();
    if (!skybox_id)
        return;
    m_skybox_model = new dExtSimpleModel_c;
    u16 fileID = s_skybox_file_ids[skybox_id - 1];
    m_skybox_model->load_and_set_file(fileID, 0, SKYBOX_POLYGON_ID);
}

struct Inner {
    char pad[0x30];
    u16 count;
    u8* ids;
    char pad38[0x8];
};

struct Component {
    char pad[0x24];
    u32 flags;
    char pad28[0x8];
};

struct LocalModelComponents {
    void* sub;
    Component* components;
};

void dScStage_c::render_model_transparent()
{
    ModelParts* components = &m_model.data;
    BMDBone* bone = components->model_file->bones;
    StageAreaInfo* area = m_areas;
    int area_index;
    for (area_index = 0; area_index < s_level_info->count; area_index++, area++, bone++) {
        if (area->m_showing != 0) {
            u8* material_ids = bone->material_ids;
            u16 material_index;
            for (material_index = 0; material_index < bone->num_materials; material_index++) {
                BMDMaterial* material = &components->materials[*material_ids];
                if ((material->flags & BMD_MATERIAL_POLYGON_ID_MASK) != BMD_MATERIAL_POLYGON_ID_MASK)
                    material->flags &= ~BMD_MATERIAL_FLAG_HIDDEN;
                else
                    material->flags |= BMD_MATERIAL_FLAG_HIDDEN;
                material_ids++;
            }
        }
    }
    m_model.render(&s_stage_model_scale);
}

void dScStage_c::render_model()
{
    ModelParts* components = &m_model.data;
    BMDBone* bone = components->model_file->bones;
    StageAreaInfo* area = m_areas;
    int area_index;

    for (area_index = 0; area_index < s_level_info->count; area_index++) {
        u8 showing = area->m_showing;
        u8* material_ids = bone->material_ids;

        if (showing != 0) {
            u16 material_index;
            for (material_index = 0; material_index < bone->num_materials; material_index++) {
                u8 material_id = *material_ids;
                BMDMaterial* material = &components->materials[material_id];
                material_ids++;
                u32 flags_test = material->flags;
                if ((flags_test & BMD_MATERIAL_POLYGON_ID_MASK) == BMD_MATERIAL_POLYGON_ID_MASK) {
                    u32* flags = &material->flags;
                    *flags &= ~BMD_MATERIAL_FLAG_HIDDEN;
                } else {
                    u32* flags = &material->flags;
                    *flags |= BMD_MATERIAL_FLAG_HIDDEN;
                }
            }
            if (area->m_transformer != 0)
                area->m_transformer->refresh_frame(m_model.data);
        } else {
            u16 material_index;
            for (material_index = 0; material_index < bone->num_materials; material_index++) {
                u8 material_id = *material_ids;
                BMDMaterial* material = &components->materials[material_id];
                material->flags |= BMD_MATERIAL_FLAG_HIDDEN;
                material_ids++;
            }
        }

        area++;
        bone++;
    }

    m_model.render(&s_stage_model_scale);
}

struct Tex {
    char* name;
    char pad[0x10];
};
struct Pal {
    char* name;
    char pad[0xc];
};

struct TexPalEntry {
    u32 tex_idx;
    u32 pal_idx;
    char pad1[0x14];
    u32 tex_image_param;
    u32 palette_base;
    char pad2[0xc];
};

struct TexPalModel {
    char pad0[0x18];
    struct Tex* tex_arr;
    char pad1[4];
    struct Pal* pal_arr;
    u32 count;
};

struct Arg {
    struct TexPalModel* model;
    struct TexPalEntry* entries;
};

extern "C" int copy_tex_pal_from_level_model(void* p)
{
    struct Arg* arg = (struct Arg*)p;
    struct Arg* level = (struct Arg*)s_level_model_data;
    int result = 1;
    struct TexPalEntry* sbase = level->entries;
    struct TexPalModel* a = arg->model;
    struct Tex* atex = a->tex_arr;
    struct TexPalModel* sm = level->model;
    struct Tex* mtex = sm->tex_arr;
    struct Pal* mpal = sm->pal_arr;
    struct Pal* apal = a->pal_arr;
    struct TexPalEntry* e = arg->entries;
    u32 i;

    for (i = 0; i < a->count; i++) {
        char* tex_name = atex[e->tex_idx].name;
        char* pal_name = apal[e->pal_idx].name;
        struct TexPalEntry* s = sbase;
        int found = 0;
        u32 j;
        for (j = 0; j < sm->count; j++) {
            if (strcmp(tex_name, mtex[s->tex_idx].name) == 0
                && strcmp(pal_name, mpal[s->pal_idx].name) == 0) {
                e->tex_image_param = s->tex_image_param;
                e->palette_base = s->palette_base;
                found = 1;
            }
            s++;
        }
        if (!found)
            result = 0;
        e++;
    }
    return result;
}

void dScStage_c::load_texture_transformers()
{
    struct LevelTexAnim* entry = s_level_info->entries;
    StageAreaInfo* area = m_areas;
    BMDFile* model_file = m_model.data.model_file;
    int area_index;
    for (area_index = 0; area_index < s_level_info->count; area_index++) {
        if (entry->bta) {
            dExtAnmTexSRT_c::prepare(*model_file, *entry->bta);
            area->m_transformer = new dExtAnmTexSRT_c;
            area->m_transformer->set_file(*entry->bta, ANIM_LOOP, FX32_ONE, 0);
        }
        entry++;
        area++;
    }
}

void dScStage_c::load_model()
{
    m_model.load_and_set_file(s_level_info->model_file, 1, -1);
    BMDFile* model_file;
    unsigned int material_count;
    BMDMaterial* material;
    unsigned int material_index;
    ModelParts* components;

    components = &m_model.data;
    model_file = components->model_file;
    material = components->materials;
    material_count = model_file->num_materials;
    material_index = 0;
    while (material_index < material_count) {
        unsigned int flags = material->flags;
        material_index++;
        if ((flags & BMD_MATERIAL_POLYGON_ID_MASK) != BMD_MATERIAL_POLYGON_ID_MASK) {
            material->flags = (flags & ~BMD_MATERIAL_ALPHA_FOG_MASK) | BMD_MATERIAL_ALPHA_FOG_DEFAULT;
        }
        material++;
    }
    s_level_model_data = (int)components;
}

void dScStage_c::render_fog()
{
    DistanceFog* fog = 0;
    if (g_current_sublevel == SUBLEVEL_CASTLE_2F)
        fog = daMugenBGM_c::get_active_fog();
    if (fog == 0) {
        dCamera_c* camera = g_camera;
        fog = m_fog;
        if (camera->is_underwater())
            fog++;
    }
    G3X_SetFog(fog->m_enabled, 0, fog->m_shift, fog->m_offset);
    G3X_SetFogColor(fog->m_color, FOG_COLOR_ALPHA);
    G3X_SetFogTable(fog);
}

void dScStage_c::load_fog()
{
    unsigned char normal_density = 0;
    unsigned char underwater_density = FOG_DEFAULT_UNDERWATER_DENSITY;
    int density_index;
    for (density_index = 0; density_index < FOG_NUM_DENSITIES; density_index++) {
        m_fog[0].m_density[density_index] = normal_density;
        m_fog[1].m_density[density_index] = underwater_density;
        normal_density += FOG_NORMAL_DENSITY_STEP;
        underwater_density += FOG_UNDERWATER_DENSITY_STEP;
    }
    m_fog[0].m_enabled = 0;
    m_fog[1].m_enabled = 1;
    m_fog[1].m_shift = FOG_DEFAULT_SHIFT;
    m_fog[1].m_offset = 0;
    m_fog[1].m_color = GX_RGB(0, 0, 24);
    if (s_num_fog_objs == 0) {
        return;
    }
    {
        FogEntry* fog_record = (FogEntry*)s_fog_objs;
        DistanceFog* fog = m_fog;
        int fog_index;
        for (fog_index = 0; fog_index < s_num_fog_objs; fog_index++) {
            if (fog_record->enabled != 1) {
                fog->m_enabled = 0;
            } else {
                unsigned short color = ((fog_record->red >> 3) | ((fog_record->fog_green >> 3) << 5))
                        | ((fog_record->fog_blue >> 3) << 10);
                fog->init(color, fog_record->fog_near, fog_record->fog_far);
            }
            fog_record++;
            fog++;
        }
    }
}

int dScStage_c::can_pause()
{
    if (!IsVsMode())
        return 1;
    if (g_session_state != SESSION_NONE)
        return 0;
    if (g_vs_countdown_number != 0 || (g_vs_timer_tick_timer == 0 && g_game_over_screen_active != 0))
        return 0;
    return 1;
}

void dScStage_c::on_pending_destroy()
{ }

void stage_render_hook_stub(void);
extern "C" void session_draw_link_icon(void);
void cap_icon_mgr_update(void);
int dScStage_c::render()
{
    if (((g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) & 0xff) == 0) {
        StageAreaInfo* area = m_areas;
        int area_index;
        for (area_index = 0; area_index < s_level_info->count; area_index++, area++) {
            if (area->m_showing != 0 && area->m_transformer != 0)
                area->m_transformer->advance();
        }
        m_particle.refresh_frame();
    }
    stage_render_hook_stub();
    render_fog();
    {
        dExtSimpleModel_c* skybox = m_skybox_model;
        if (skybox != 0) {
            Mat4x3* transform_value = &skybox->mat4x3;
            FxVec3* camera_position = &g_camera->pos;
            transform_value->t.x = camera_position->x >> 3;
            transform_value->t.y = camera_position->y >> 3;
            transform_value->t.z = camera_position->z >> 3;
            m_skybox_model->render(0);
        }
    }
    render_model();
    dExtShadowModel_c::render_all();
    render_model_transparent();
    {
        if (IsVsMode()) {
            if (g_vs_msg_box_open == 0 && g_game_paused == GAME_PAUSE_NONE) {
                render_vs_mode_countdown();
                render_vs_mode_new_star();
                if (g_vs_exit_screen_active != 0 && s_vs_exit_screen_step != VS_EXIT_STEP_DONE)
                    render_bouncing_arrows();
            }
            session_draw_link_icon();
        }
    }
    dCc_c::process();
    cap_icon_mgr_update();
    {
        int position_xor = 0;
        int wing_bits = 0;
        int player_index = 0;
        int player_count = g_num_players;
        for (; player_index < player_count; player_index++) {
            daPly_c* player = g_players[player_index];
            if (player != 0) {
                u8 has_wings = player->m_has_wings;
                FxVec3* position = &player->m_pos;
                position_xor ^= (u8)(position->z ^ (position->x ^ position->y));
                wing_bits |= (u8)((has_wings & 1) << player_index);
            }
        }

        set_link_byte(LINK_BYTE_SYNC_POSITION, position_xor);
        set_link_byte(LINK_BYTE_SYNC_WINGS, wing_bits);
    }
    if (g_game_paused != GAME_PAUSE_NONE) {
        ps_render();
    } else if (g_level_clear_screen_active != 0 && g_level_clear_step != LC_STEP_INIT) {
        int coin_counter_y = (sublevel_to_level(g_last_course_sublevel) < COURSE_KOOPA1)
                ? LC_COIN_COUNTER_Y
                : LC_COIN_COUNTER_Y_BELOW_CONGRATS;
        if (s_level_clear_new_record != 0)
            coin_counter_y += LC_NEW_RECORD_SHIFT_Y;
        g_oam::render(0, &g_oam::COIN, LC_COIN_ICON_X, coin_counter_y, -1, -1, 0);
        g_oam::render(0, &g_oam::g_times, LC_COIN_TIMES_X, coin_counter_y + LC_COIN_TIMES_DY, -1, -1, 0);
        render_number(s_level_clear_coin_count, LC_COIN_NUMBER_X, coin_counter_y, 1, 8);
    }
    lc_render();
    return 1;
}

void update_open_message_vs();
void pause_music_immediately();
void open_message_vs(int msgID);
extern "C" {
void run_link_error_loop();
void turn_screens_back_on();
void session_leave();
}

static inline int has_connection_error()
{
    return g_session_state == SESSION_CONNECTION_ERROR;
}

static inline u32 mask_off(u32 x, u32 m)
{
    return x & ~m;
}

int dScStage_c::behavior()
{
    g_actor_update_mask = g_next_actor_update_mask;
    check_camera_input();
    check_input();
    if (s_pause_input_lockout != 0)
        s_pause_input_lockout -= 1;
    if (g_game_paused == GAME_PAUSE_CLOSING && s_menu_wait_timer == 0)
        ps_cleanup();
    CutsceneScript::process();
    if (g_scene_fader->is_at_start() == 0) {
        dExtShadowModel_c::clean_all();
        return 1;
    }
    {
        if (!IsVsMode()) {
            update_message();
        } else {
            u8 vs_msg_open = g_vs_msg_box_open;
            if (vs_msg_open != 0) {
                DialogMessage::update_open_message_vs();
                if (g_vs_msg_state >= (unsigned)MSG_STATE_WAIT_PAGE)
                    run_link_error_loop();
                return 1;
            }
            if (g_session_state != SESSION_NONE) {
                if (has_connection_error()) {
                    if (vs_msg_open == 0) {
                        turn_screens_back_on();
                        sound_play_bank2_2_d(NCS_SE_BTL_CONNECT_ERROR);
                        pause_music_immediately();
                        session_leave();
                        DialogMessage::open_message_vs(MSG_VS_CONNECTION_ERROR);
                    }
                    return 1;
                }
            }
            {
                int cnt = 0;
                int i;
                for (i = 0; i < NUM_PLAYERS_MAX; i++) {
                    daPly_c* p = g_players[i];
                    if (p != 0) {
                        if (is_level_entry_done(p) == 1)
                            cnt++;
                    }
                }
                if (cnt >= g_session_player_count) {
                    if (s_vs_countdown_timer == VS_COUNTDOWN_STEP_FRAMES
                        && g_vs_countdown_number == VS_COUNTDOWN_START)
                        sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
                    if (g_game_paused == GAME_PAUSE_NONE) {
                        if (s_vs_countdown_timer != 0 || g_vs_countdown_number != 0) {
                            s_vs_countdown_timer -= g_frame_step;
                            if (s_vs_countdown_timer == 0 && g_vs_countdown_number != 0) {
                                g_vs_countdown_number -= 1;
                                s_vs_countdown_timer = VS_COUNTDOWN_STEP_FRAMES;
                                if (g_vs_countdown_number != 0) {
                                    sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
                                } else {
                                    sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_0);
                                    Audio::load_and_set_music_layer1(NCS_BGM_VSATHRETIC);
                                }
                            }
                        }
                    }
                }
            }
            if (g_vs_timer_tick_timer == 0 && g_game_over_screen_active != 0) {
                if (g_session_state == SESSION_NONE) {
                    if (g_next_sublevel < 0 && g_transition_fader == 0) {
                        if (g_vs_exit_screen_active == 0 && s_vs_exit_screen_step == VS_EXIT_STEP_MENU)
                            ve_init();
                        else
                            ve_update();
                    }
                } else {
                    dScene_c::start_scene_fade(PROFILE_RESULT, 0, FADE_COLOR_BLACK);
                    g_session_active = 1;
                    g_transition_fader = 0;
                }
                Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
            }
        }
    }
    if (g_next_sublevel >= 0) {
        int lvl = sublevel_to_level(g_next_sublevel);
        int lvl2 = sublevel_to_level(g_current_sublevel);
        if (!is_castle_fall_cutscene_running() && lvl <= COURSE_RAINBOW_CRUISE && lvl != lvl2
            && g_checkpoint_sublevel < 0
            && (g_next_sublevel != SUBLEVEL_TERESA_HOUSE || s_next_entrance_id != TERESA_HOUSE_MAIN_ENTRANCE
            )) {
            dScene_c::set_scene_to_spawn(PROFILE_STAR_SELECT, 0);
        } else {
            dScene_c::set_scene_to_spawn(PROFILE_STAGE, 0);
        }
        if ((is_level_inside_castle(g_current_sublevel) == 0 || is_level_inside_castle(g_next_sublevel) == 0)
            && (is_level_tiny_huge_island_outside(g_current_sublevel) == 0
                || is_level_tiny_huge_island_outside(g_next_sublevel) == 0)) {
            if (!is_castle_fall_cutscene_running())
                Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
        }
    } else if (g_level_clear_screen_active != 0) {
        lc_update();
    } else if (g_game_paused != GAME_PAUSE_NONE) {
        ps_update();
    } else {
        u32 pi = g_active_player_slot;
        u16 h1 = g_pad_data[pi].held;
        if ((((h1 & PAD_BUTTON_L) == 0 && (h1 & PAD_BUTTON_R) == 0)
             || (g_pad_data[pi].pressed & PAD_BUTTON_START) == 0)
            && g_msg_box_open == 0 && g_transition_fader == 0 && can_pause() != 0 && is_pause_disabled() == 0
            && (u8)(g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) == 0
            && mask_off(g_next_actor_update_mask, 0) == 0) {
            int isVsMode = IsVsMode();
            if ((isVsMode && g_session_state == SESSION_NONE)
                || (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)) {
                if (!is_castle_fall_cutscene_running()) {
                    if (!is_kuppa_script_running()) {
                        if (s_pause_input_lockout == 0) {
                            u32 pj = g_active_player_slot;
                            int h2 = g_pad_data[pj].pressed;
                            int t8 = h2 & PAD_BUTTON_START;
                            if ((t8 != 0 && (g_pad_data[pj].held & PAD_BUTTON_SELECT) == 0)
                                || (!isVsMode && t8 == 0 && (h2 & PAD_BUTTON_SELECT) != 0)) {
                                g_game_paused = GAME_PAUSE_OPEN;
                                sound_play_bank2_2_d(NCS_SE_SYS_PAUSE_ON);
                                if (g_race_timer.m_is_running != 0) {
                                    g_race_timer.stop_timer();
                                    s_paused_during_timer = 1;
                                }
                                if (g_pad_data[g_active_player_slot].held & PAD_BUTTON_SELECT)
                                    s_paused_with_select = 1;
                                else
                                    s_paused_with_select = 0;
                                ps_init();
                                ps_update();
                            }
                        }
                    }
                }
            }
        }
    }
    if ((u8)(g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) == 0) {
        if ((g_next_actor_update_mask & ~ACTOR_UPDATE_MASK_KUPPA_SCRIPT) == 0)
            dExtShadowModel_c::clean_all();
    }
    return 1;
}

void dScStage_c::check_input()
{
    if (!IsVsMode()) {
        if (is_castle_fall_cutscene_running() || !(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)
            || (g_msg_box_open == 0 && is_kuppa_script_running())) {
            {
                PadInputState* pad_state = g_controller_inputs;
                int player_index;
                for (player_index = 0; player_index < NUM_PLAYERS_MAX; player_index++) {
                    pad_state->touching = 0;
                    pad_state->delay = 0;
                    pad_state->cnt = 0;
                    pad_state->mag = 0;
                    pad_state->nx = 0;
                    pad_state->ny = 0;
                    pad_state->ang = 0;
                    pad_state->held = 0;
                    pad_state->pressed = 0;
                    pad_state++;
                }
            }
            return;
        }
    }
    PadInputState* pad_state = g_controller_inputs;
    int player_index = 0;
    int player_count = g_num_players;
    int touch_x;
    int touch_y;
    u8* player_input_state;
    if (player_count <= 0)
        return;
    player_input_state = g_camera_press_state;
    do {
        u32 held = g_pad_data[player_index].held;
        u32 pressed = g_pad_data[player_index].pressed;
        u8 touched = g_touch_info[player_index].held;
        if ((touched != 0 && g_msg_box_open != 0) || (*player_input_state != 1 && touched != 0)) {
            pad_state->touching = 1;
            dec_if_above0_byte(&pad_state->cnt);
            {
                int touch_started
                        = (g_touch_info[player_index].held != 0 && g_touch_info[player_index].edge != 0);
                if (touch_started != false) {
                    if (pad_state->cnt != 0) {
                        int origin_y = g_touch_info[player_index].y - pad_state->dy;
                        int origin_x = g_touch_info[player_index].x - pad_state->dx;
                        if (origin_x < 0)
                            origin_x = 0;
                        else if (origin_x > SCREEN_MAX_X)
                            origin_x = SCREEN_MAX_X;
                        if (origin_y < 0)
                            origin_y = 0;
                        else if (origin_y > SCREEN_MAX_Y)
                            origin_y = SCREEN_MAX_Y;
                        pad_state->tx = origin_x;
                        pad_state->ty = origin_y;
                    } else {
                        pad_state->delay = TOUCH_DELAY_FRAMES;
                    }
                }
            }
            if (dec_if_above0_byte(&pad_state->delay) != 0) {
                pad_state->tx = g_touch_info[player_index].x;
                pad_state->ty = g_touch_info[player_index].y;
                pad_state->mag = 0;
                pad_state->nx = 0;
                pad_state->ny = 0;
                pad_state->ang = 0;
            } else {
                int delta_x;
                int delta_y;
                int distance;
                int max_distance;
                touch_x = g_touch_info[player_index].x;
                touch_y = g_touch_info[player_index].y;
                delta_x = touch_x - pad_state->tx;
                delta_y = touch_y - pad_state->ty;
                pad_state->dx = delta_x;
                pad_state->dy = delta_y;
                {
                    s64 distance_squared = (s64)delta_x * delta_x;
                    distance_squared += (s64)delta_y * delta_y;
                    distance = CoreLib::sqrt(distance_squared);
                }
                if (pad_state->mode == CONTROLLER_MODE_DUAL_HAND)
                    max_distance = TOUCH_STICK_RADIUS_DUAL_HAND;
                else
                    max_distance = TOUCH_STICK_RADIUS;
                if (distance > max_distance) {
                    int scale = FX_Div(max_distance, distance);
                    delta_x = FX_MUL(delta_x, scale);
                    pad_state->tx = touch_x - delta_x;
                    delta_y = FX_MUL(delta_y, scale);
                    pad_state->ty = touch_y - delta_y;
                    distance = max_distance;
                } else if (distance < TOUCH_STICK_DEAD_ZONE) {
                    distance = 0;
                }
                pad_state->mag = (distance << 12) / max_distance;
                pad_state->nx = (delta_x << 12) / max_distance;
                pad_state->ny = (delta_y << 12) / max_distance;
                pad_state->ang = CoreLib::atan2(delta_x, delta_y);
            }
        } else {
            int touch_ended;
            int direction_buttons;
            touch_ended = (touched == 0 && g_touch_info[player_index].edge != 0);
            if (touch_ended != false)
                pad_state->cnt = TOUCH_DELAY_FRAMES;
            dec_if_above0_byte(&pad_state->cnt);
            pad_state->touching = 0;
            direction_buttons = 0;
            if (pad_state->mode == CONTROLLER_MODE_STANDARD)
                direction_buttons = g_pad_data[player_index].held & PAD_PLUS_KEY_MASK;
            pad_state->ang = s_d_pad_angles[direction_buttons >> 4];
            if (direction_buttons != 0) {
                pad_state->mag = FX32_ONE;
                pad_state->nx = FX_SinIdx((u16)pad_state->ang >> 4);
                pad_state->ny = FX_CosIdx((u16)pad_state->ang >> 4);
            } else {
                pad_state->mag = 0;
                pad_state->nx = 0;
                pad_state->ny = 0;
            }
        }
        {
            if (!is_kuppa_script_running()) {
                u16* button_map = g_button_maps_by_control_mode[pad_state->mode];
                u32 button_index = 0;
                do {
                    if (held & 1)
                        pad_state->held |= *button_map;
                    held >>= 1;
                    if (pressed & 1)
                        pad_state->pressed |= *button_map;
                    pressed >>= 1;
                    button_map++;
                    button_index++;
                } while (button_index < NUM_PAD_BUTTON_BITS);
                if (pad_state->mode != CONTROLLER_MODE_DUAL_HAND
                    && (pad_state->held & (PAD_BUTTON_L | PAD_BUTTON_R)) == (PAD_BUTTON_L | PAD_BUTTON_R)) {
                    pad_state->held |= PLAYER_INPUT_CAM_CENTER;
                    if (pad_state->pressed & (PAD_BUTTON_L | PAD_BUTTON_R)) {
                        pad_state->pressed |= PLAYER_INPUT_CAM_CENTER;
                    }
                }
            }
        }
        player_input_state++;
        player_index++;
        pad_state++;
    } while (player_index < g_num_players);
}

void DistanceFog::init(unsigned short color, fx32 fog_near, fx32 fog_far)
{
    int dist;
    int step;
    int i;
    u8* p;

    this->m_enabled = 1;
    dist = FX32_CONST(40) - (fog_near << 4);
    this->m_color = color;
    this->m_shift = FOG_DEFAULT_SHIFT;
    this->m_offset = 0;
    if (dist >= FX32_CONST(128))
        dist = FX32_CONST(128) - 1;
    step = (FX32_CONST(256) - (fog_far << 4) - dist) >> 5;
    p = this->m_density;
    for (i = 0; i < FOG_NUM_DENSITIES; i++) {
        if (dist <= 0) {
            *p = 0;
        } else if (dist > FX32_CONST(128)) {
            *p = FOG_DENSITY_MAX;
        } else {
            *p = (dist >> 12);
        }
        p++;
        dist += step;
    }
}

void set_touch_screen_delay(void)
{
    PadInputState* p = g_controller_inputs;
    int i;
    for (i = 0; i < g_num_players; i++) {
        p->delay = TOUCH_DELAY_FRAMES;
        p++;
    }
}

void reset_input(void)
{
    PadInputState* p = g_controller_inputs;
    int i;
    for (i = 0; i < g_num_players; i++) {
        u8 mode;
        if (!IsVsMode())
            mode = p->mode;
        else
            mode = get_controller_mode(i);
        MI_CpuClear8(p, sizeof(PadInputState));
        p->mode = mode;
        p->delay = TOUCH_DELAY_FRAMES;
        p++;
    }
}

extern "C" {
void unload_archive(int);
}

static inline void destroy_virt(void** o)
{
    if (o)
        ((void (*)(void*))((void**)o[0])[1])(o);
}

int dScStage_c::cleanup_resources()
{
    u32 file_index;

    for (file_index = 0; file_index < NUM_STAGE_COMMON_MODEL_FILES; file_index++)
        s_stage_common_model_files[file_index]->release();

    {
        if (!is_castle_fall_cutscene_running())
            Audio::reset_player_voice_group();
    }
    CutsceneScript::wrap_up();
    g_graph_callback = 0;

    {
        dExtSimpleModel_c* skybox = m_skybox_model;
        if (skybox)
            delete skybox;
    }

    {
        StageAreaInfo* area = m_areas;
        int area_index;
        for (area_index = 0; area_index < s_level_info->count; area_index++, area++) {
            dExtAnmTexSRT_c* transformer = area->m_transformer;
            if (transformer)
                delete transformer;
            {
                MinimapChangeNode* block = (MinimapChangeNode*)area->m_block_list;
                while (block) {
                    MinimapChangeNode* next = block->next;
                    ::operator delete(block);
                    block = next;
                }
            }
        }
    }

    s_level_model_data = 0;
    s_stage_areas = 0;
    dScene_c::set_and_stop_color_fader();
    g_transition_fader = 0;
    delete[] s_wipes;
    s_wipes = 0;
    clean_common_model_data_arr();
    m_mesh_collider.disable();
    dScStage_c::reset_mesh_colliders();
    deallocate(m_mesh_collider.get_file());
    unload_level_overlays(g_current_sublevel);
    if (g_current_sublevel == SUBLEVEL_MAIN_CASTLE)
        unload_archive(ARCHIVE_AR1);

    {
        int player_index;
        for (player_index = 0; player_index < NUM_PLAYERS_MAX; player_index++)
            g_players[player_index] = 0;
    }
    g_camera = 0;
    g_game_paused = GAME_PAUSE_NONE;
    DialogMessage::reset_all_globals();

    {
        u8 mode = g_game_mode;
        int reset_sequence_counts = 0;
        s_selected_menu_button = 0;
        g_level_clear_step = LC_STEP_INIT;
        s_menu_highlight_delay = 0;
        s_level_clear_new_record = 0;
        g_level_clear_screen_active = 0;
        if (mode == CONTROLLER_MODE_TOUCH)
            reset_sequence_counts = 1;
        if (reset_sequence_counts) {
            Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_PLAYER_TRG, PLAYER_TRG_SEQS_DEFAULT);
            Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_PLAYER_LEV, 1);
        }
    }
    return 1;
}

void reset_input(void);
extern "C" int sublevel_to_level(int i);
extern "C" void initialise3_d_graphics(int arg);
extern "C" void initialise_vram_globals(void);
void clear_active_mesh_colliders(void);
int get_sound_group_id(int level, int mode);
extern "C" void load_debug_font(void);
int is_level_inside_castle(int level);
int is_level_tiny_huge_island_outside(int level);
extern "C" int link_get_mode(void);
extern "C" u32 link_get_frame_counter(void);
extern "C" {
void enable3_d_engines(void);
void unload_archive(int i);
void load_text_narcs(void);
int load_archive(int idx);
int session_is_handshake_done(void);
void random_state_seed(int* p, int v);
}
void cap_icon_mgr_reset_lists(void);

int dScStage_c::init_resources()
{
    if (m_waiting_for_load == 0) {
        if (IsVsMode()) {
            Audio::SeqPlayer::set_playable_seq_count(NCS_PLAYER_SE_PLAYER_TRG, PLAYER_TRG_SEQS_VS);
            int sequence_count = PLAYER_SEQS_VS;
            Audio::SeqPlayer::set_playable_seq_count(sequence_count, sequence_count);
        }
        dScene_c::initialise3_d_graphics();
        enable3_d_engines();
        g_num_players = g_match_player_count;
        g_local_player_id = get_local_player_id();
        reset_input();
        g_game_paused = GAME_PAUSE_NONE;

        int next_level = sublevel_to_level(g_next_sublevel);
        int previous_level = sublevel_to_level(g_current_sublevel);
        u32 sublevel_bit = ((u8)g_next_sublevel + (u8)-SUBLEVEL_KOOPA1_BOSS) & 0xFF;
        int is_boss_fight = 0;
        if (sublevel_bit <= SUBLEVEL_EX_WARIO - SUBLEVEL_KOOPA1_BOSS) {
            if ((1 << sublevel_bit) & BOSS_FIGHT_SUBLEVEL_BITS)
                is_boss_fight = 1;
        }

        if (IsVsMode() || s_return_state == LEVEL_RETURN_DEATH || is_boss_fight || next_level == COURSE_CASTLE
            || next_level != previous_level) {
            int row = 0;
            s_event_flags = 0;
            do {
                int column = 0;
                do {
                    s_actor_death_table[row][column] = 0;
                    column += 1;
                } while (column < DEATH_TABLE_WORDS);
                row += 1;
            } while (row < NUM_DEATH_TABLE_LEVEL_PARTS);

            if ((s32)g_num_players > 0) {
                int count = g_num_players;
                int idx = 0;
                s8* p1 = g_num_red_coins;
                s8* vs_stars = g_num_stage_stars;

                int vs_mode_counters = is_game_mode(GAME_MODE_VS);
                u8 load_mode = s_return_state;
                do {
                    if (vs_mode_counters || (is_boss_fight == 0 && load_mode != LEVEL_RETURN_EXIT)) {
                        g_num_coins[idx] = 0;
                    }
                    *p1 = 0;
                    *vs_stars = 0;
                    idx += 1;
                    p1 += 1;
                    vs_stars += 1;
                } while (idx < count);
            }
        }

        g_prev_return_state = s_return_state;
        if (g_prev_return_state == 1) {
            g_last_course_sublevel = g_current_sublevel;
            g_checkpoint_sublevel = -1;
        }

        s8 previous_sublevel = g_current_sublevel;
        g_current_sublevel = g_next_sublevel;
        g_current_entrance_id = s_next_entrance_id;
        g_current_star_id = g_next_star_id;
        g_current_area_id = -1;
        s_stage_areas = m_areas;
        g_water_height = WATER_HEIGHT_NONE;
        g_in_cannon_view = 0;
        sublevel_to_level(g_current_sublevel);

        s32 level_archive = ARCHIVE_NONE;
        if (g_current_sublevel == SUBLEVEL_VS_MAIN)
            level_archive = ARCHIVE_VS1;
        else if (g_current_sublevel == SUBLEVEL_VS_ISLAND)
            level_archive = ARCHIVE_VS2;
        else if (g_current_sublevel == SUBLEVEL_PEACH_SLIDER)
            level_archive = ARCHIVE_VS3;
        else if (g_current_sublevel == SUBLEVEL_VS_CROSS)
            level_archive = ARCHIVE_VS4;

        u32 archive_to_unload = ARCHIVE_VS1;
        do {
            if (archive_to_unload != level_archive) {
                unload_archive(archive_to_unload);
            }
            archive_to_unload += 1;
        } while (archive_to_unload <= ARCHIVE_VS4);

        load_text_narcs();
        load_archive(ARCHIVE_AR0);
        if (g_current_sublevel == SUBLEVEL_MAIN_CASTLE) {
            mHeap::Heap_t* previous_heap = g_game_heap->set_default();
            load_archive(ARCHIVE_AR1);
            previous_heap->set_default();
        }
        if (level_archive != ARCHIVE_NONE) {
            load_archive(level_archive);
        }

        ::initialise3_d_graphics(GX_ALL_DISPLAY_LAYERS);
        Gfx::disable_all_banks();
        dScStage_c::set_vram_banks();

        GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
        GXS_SetGraphicsMode(GX_BGMODE_3);
        GX_SetBGScrOffset(1);
        GX_SetPower(GX_POWER_ALL);
        GX_DispOn();
        GXS_DispOn();
        initialise_vram_globals();

        G2_SetBG1Priority(0);
        G2_SetBG1Control(
                GX_BG_SCRSIZE_TEXT_256x256,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE_0xf800,
                GX_BG_CHARBASE_0x1c000,
                GX_BG_EXTPLTT_01
        );
        G2_BG1Mosaic(false);
        g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
        g_game_over_screen_active = 0;
        g_graph_callback = &s_stage_graph_callback;
        g_next_actor_update_mask = 0;
        clear_active_mesh_colliders();
        CutsceneScript::reset();

        if (IsVsMode()) {
            g_vs_countdown_number = VS_COUNTDOWN_START;
            s_vs_countdown_timer = VS_COUNTDOWN_STEP_FRAMES;
            s_vs_new_star_timer = 0;
        } else {
            g_vs_countdown_number = 0;
            s_vs_countdown_timer = 0;
        }

        {
            int i;
            for (i = 0; i < MAX_STAR_MARKERS; i++) {
                g_star_markers[i] = 0;
            }
        }
        {
            int i;
            for (i = 0; i < NUM_MAP_CAP_ICONS; i++) {
                g_map_cap_icon_owners[i] = 0;
            }
        }
        cap_icon_mgr_reset_lists();
        {
            int i;
            for (i = 0; i < MAX_SPIKE_BOMBS; i++) {
                g_spike_bombs[i] = 0;
            }
        }

        g_num_view_objs = 0;
        s_num_teleport_dest_objs = 0;
        s_num_fog_objs = 0;
        g_num_minimap_tile_objs = 0;
        s_num_minimap_scale_objs = 0;
        g_unused_type13_objs = 0;
        g_star_camera_settings = STAR_CAMERA_SETTINGS_ALL_DEFAULT;
        load_level_overlays(g_current_sublevel);

        if (!is_castle_fall_cutscene_running()) {
            s8 sublevel = g_current_sublevel;
            int sound_group = 0;
            u8 bank = STAGE_SOUND_BANK_DEFAULT;
            if (g_current_star_id == STAR_ID_VS_SOUND_GROUP) {
                if (sublevel == SUBLEVEL_MAIN_CASTLE || sublevel == SUBLEVEL_VS_MAIN)
                    sound_group = STAGE_SOUND_GROUP_VS_MAIN;
                else if (sublevel == SUBLEVEL_PEACH_SLIDER)
                    sound_group = STAGE_SOUND_GROUP_PEACH_SLIDER;
                else if (sublevel == SUBLEVEL_VS_CROSS)
                    sound_group = STAGE_SOUND_GROUP_VS_CROSS;
                else if (sublevel == SUBLEVEL_VS_ISLAND)
                    sound_group = STAGE_SOUND_GROUP_VS_ISLAND;
            }
            if (sound_group == 0) {
                int idx = sublevel * STAGE_SOUND_ENTRIES_PER_LEVEL;
                sound_group = get_sound_group_id(sublevel, g_current_star_id);
                bank = s_stage_sound_banks[idx];
            }
            Audio::load_group_and_set_bank(sound_group, bank);
        }

        G2_SetBG0Priority(STAGE_BG0_PRIORITY);
        load_graphics2_d(g_game_mode == GAME_MODE_VS, g_current_sublevel);

        {
            u32 i;
            for (i = 0; i < NUM_STAGE_COMMON_MODEL_FILES; i++) {
                dExtSimpleModel_c::load_file(*s_stage_common_model_files[i]);
            }
        }

        u16* fader_file_ids;
        if (IsVsMode() && level_archive != ARCHIVE_NONE) {
            fader_file_ids = s_vs_wipe_file_ids;
        } else if (g_current_sublevel == SUBLEVEL_CASTLE_2F) {
            fader_file_ids = s_castle2_f_wipe_file_ids;
        } else {
            fader_file_ids = s_wipe_file_ids;
        }

        s_wipes = new dFdWipe_c[NUM_STAGE_WIPES];
        int fader_index = 0;
        int fader_offset = 0;
        do {
            ((dFdWipe_c*)((char*)s_wipes + fader_offset))->load_and_set_file(fader_file_ids[fader_index]);
            fader_index += 1;
            fader_offset += sizeof(dFdWipe_c);
        } while (fader_index < NUM_STAGE_WIPES);

        s_level_info = g_level_info_table[g_current_sublevel];
        load_model();
        g_frame_step = STAGE_START_FRAME_STEP;
        LVLOverlay* level = (LVLOverlay*)s_level_info;
        dScStage_c::load_clsn_and_objects(*level, g_current_entrance_id, m_mesh_collider);

        if (!IsVsMode()) {
            if (!is_kuppa_script_running()) {
                if (!is_level_inside_castle(g_current_sublevel)
                    || !is_level_inside_castle(previous_sublevel)) {
                    if (!is_level_tiny_huge_island_outside(g_current_sublevel)
                        || !is_level_tiny_huge_island_outside(previous_sublevel)) {
                        if (g_current_sublevel != SUBLEVEL_CASTLE_1F
                            || (g_save_block.file.event_flags & SAVE_FLAG2_CASTLE_MUSIC)) {
                            Audio::load_and_set_music_layer1(
                                    s_stage_music_ids[g_current_sublevel * STAGE_SOUND_ENTRIES_PER_LEVEL]
                            );
                            u8 local_player = g_local_player_id;
                            if (g_players[local_player]->m_has_wings != 0) {
                                Audio::set_music(local_player, NCS_BGM_MUTEKI);
                            }
                        }
                    }
                }
            }
        }

        if (link_get_mode() != LINK_MODE_CHILD && level_archive != ARCHIVE_NONE) {
            unload_archive(level_archive);
        }
        load_debug_font();
        load_fog();
        load_texture_transformers();
        load_skybox();
        g_stage_resources_ready = 1;
        m_particle.initialise();

        u8 prev_return_state = g_prev_return_state;
        g_vs_exit_screen_active = 0;
        s_vs_exit_screen_step = VS_EXIT_STEP_MENU;
        g_show_touch_screen_arrows = 0;
        s_pause_input_lockout = 0;
        if (prev_return_state != 1) {
            g_level_clear_screen_active = 0;
            g_level_clear_step = LC_STEP_INIT;
        }
        g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;

        GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
        if (!is_castle_fall_cutscene_running()) {
            GXS_SetVisiblePlane(g_sub_screen_layers);
        }
        dCc_c::s_list_head = 0;
        dExtShadowModel_c::clean_all();
        g_next_sublevel = -1;

        if (g_session_state != SESSION_NONE) {
            m_waiting_for_load = 1;
        }
    }

    if (m_waiting_for_load != 0) {
        if (session_is_handshake_done() == 0)
            return -1;
    }

    g_session_active = 0;
    random_state_seed(&g_actor_rng.value, link_get_frame_counter());
    g_num_vs_stars_collected = 0;
    u32 idx = link_get_frame_counter() % NUM_VS_STAR_SPAWN_ORDERS;
    g_vs_star_spawn_order = (u8*)g_vs_star_spawn_orders[idx];

    return 1;
}

enum ZN10DScStageC14LoadGraphics2DEbiAssetId {
    ASSET_D_2D_FRAMEWORK_PAGE_NSC_BIN = 0x022f,
    ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN = 0x0230,
    ASSET_D_2D_OP_BG_CL01_NCG_BIN = 0x0239,
    ASSET_D_2D_OP_BG_CL01_NSC_BIN = 0x023a,
    ASSET_D_2D_OP_BG_CL02_NSC_BIN = 0x023b,
    ASSET_D_2D_OP_BG_CL_NCL_BIN = 0x023c,
    ASSET_D_2D_OP_OBJ_CL_NCG_BIN = 0x023d,
    ASSET_D_2D_OP_OBJ_CL_NCL_BIN = 0x023e,
    ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN = 0x025c
};

extern "C" void load_font(u8 arg);
extern "C" int get_owner_language(void);
void load_controller_mode_text(int message_id);
void load_font3_d(void);
extern "C" {
void set_bg0_offset(int a, int b);
u32 load_compressed_file_at(int fileID, void* target);
int load_file_at(int handle, void* dest);
void set_sub_bg0_offset(int a, int b);
void set_sub_bg1_offset(int a, int b);
void set_sub_bg2_offset(int a, int b);
}

void dScStage_c::load_graphics2_d(bool vs_mode, int sublevel)
{
    char* screen_map;
    char* sub_bg2_screen;

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x00000
    );
    G2_BG3Mosaic(0);
    set_bg0_offset(0, 0);

    G2_SetBG2Priority(1);
    G2_BG2Mosaic(0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x10000
    );

    if (vs_mode == 0) {
        load_font(0);
        if (get_owner_language() == OS_LANGUAGE_SPANISH) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN, G2_GetBG2CharPtr());
        } else {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN, G2_GetBG2CharPtr());
        }
        load_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN, (void*)HW_BG_PLTT);
        screen_map = (char*)G2_GetBG2ScrPtr();
        load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN, screen_map);
        load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN, screen_map + BG1_MAP_SELECT);
        load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN, screen_map + BG1_MAP_SAVE);
        load_controller_mode_text(MSG_CONTROLLER_MODE);
    } else {
        load_font3_d();
    }

    if (is_game_mode(GAME_MODE_ADVENTURE) && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
        && !is_kuppa_script_running()) {
        G2S_SetBG0Priority(0);
        G2S_BG0Mosaic(0);
        G2S_SetBG0Control(
                GX_BG_SCRSIZE_TEXT_512x512,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE_0x8000,
                GX_BG_CHARBASE_0x00000,
                GX_BG_EXTPLTT_01
        );
        G2S_SetBG1Priority(0);
        G2S_BG1Mosaic(0);
        G2S_SetBG1Control(
                GX_BG_SCRSIZE_TEXT_512x512,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE_0xa000,
                GX_BG_CHARBASE_0x00000,
                GX_BG_EXTPLTT_01
        );
        G2S_SetBG1Priority(0);
        G2S_BG1Mosaic(0);
        G2S_SetBG2ControlText(
                GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xc000, GX_BG_CHARBASE_0x00000
        );

        load_compressed_file_at(ASSET_D_2D_OP_BG_CL01_NCG_BIN, G2S_GetBG0CharPtr());
        load_file_at(ASSET_D_2D_OP_BG_CL_NCL_BIN, (void*)HW_DB_BG_PLTT);
        load_compressed_file_at(ASSET_D_2D_OP_BG_CL02_NSC_BIN, G2S_GetBG0ScrPtr());
        load_compressed_file_at(ASSET_D_2D_OP_BG_CL01_NSC_BIN, G2S_GetBG1ScrPtr());
        load_compressed_file_at(ASSET_D_2D_OP_OBJ_CL_NCG_BIN, G2S_GetOBJCharPtr());
        load_file_at(ASSET_D_2D_OP_OBJ_CL_NCL_BIN, (void*)HW_DB_OBJ_PLTT);
        {
            char* clear_screen_map = (char*)G2S_GetBG2ScrPtr();
            volatile u16 fill_tile = CLEAR_SCREEN_FILL_TILE;
            MI_CpuFill16(clear_screen_map, fill_tile, BG_SCREEN_MAP_SIZE);
        }
        g_sub_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
        set_sub_bg0_offset(0, 0);
        set_sub_bg1_offset(0, 0);
        set_sub_bg2_offset(0, 0);
        return;
    }

    G2S_SetBG0Priority(0);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x9000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x6000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG2Priority(STAGE_BG2_PRIORITY);
    G2S_BG2Mosaic(0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x00000
    );

    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        load_compressed_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        load_compressed_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        load_compressed_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        load_compressed_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN, G2S_GetBG0CharPtr());
    } else {
        load_compressed_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN, G2S_GetBG0CharPtr());
    }

    load_file_at(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN, (void*)HW_DB_BG_PLTT);
    screen_map = (char*)G2S_GetBG1ScrPtr();
    load_compressed_file_at(FILE_D_2D_FRAMEWORK_SELECT_NSC_BIN, screen_map + BG1_MAP_SELECT);
    load_compressed_file_at(FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN, screen_map + BG1_MAP_SAVE);

    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        load_compressed_file_at(
                FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN, screen_map + BG1_MAP_PLAY_MODE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_OPTION_S_NSC_BIN, screen_map + BG1_MAP_OPTION);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        load_compressed_file_at(
                FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN, screen_map + BG1_MAP_PLAY_MODE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_OPTION_I_NSC_BIN, screen_map + BG1_MAP_OPTION);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        load_compressed_file_at(
                FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN, screen_map + BG1_MAP_PLAY_MODE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_OPTION_G_NSC_BIN, screen_map + BG1_MAP_OPTION);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        load_compressed_file_at(
                FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN, screen_map + BG1_MAP_PLAY_MODE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_OPTION_F_NSC_BIN, screen_map + BG1_MAP_OPTION);
    } else {
        load_compressed_file_at(
                FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN, screen_map + BG1_MAP_PLAY_MODE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_OPTION_E_NSC_BIN, screen_map + BG1_MAP_OPTION);
    }

    sub_bg2_screen = (char*)G2S_GetBG2ScrPtr();
    load_compressed_file_at(FILE_D_2D_TOUCH_AREA_MODEAB_NSC_BIN, sub_bg2_screen);
    load_compressed_file_at(FILE_D_2D_TOUCH_AREA_MODEC_NSC_BIN, sub_bg2_screen + BG2_MAP_TOUCH_AREA_MODEC);

    if (vs_mode != 0) {
        if (g_session_state != SESSION_NONE) {
            return;
        }
        if (get_owner_language() == OS_LANGUAGE_SPANISH) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN, G2_GetBG2CharPtr());
        } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN, G2_GetBG2CharPtr());
        } else {
            load_compressed_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN, G2_GetBG2CharPtr());
        }
        load_file_at(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN, (void*)HW_BG_PLTT);
        load_compressed_file_at(
                ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN,
                (char*)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN, screen_map + BG1_MAP_GAMEOVER_NO_SAVE);
        return;
    }

    if (sublevel_to_level(sublevel) == COURSE_CASTLE) {
        volatile u16 blank_tile = 0;
        MI_CpuFill16(screen_map, blank_tile, BG_SCREEN_ROW_BYTES);
        load_compressed_file_at(ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN, screen_map + BG_SCREEN_ROW_BYTES);
        load_compressed_file_at(
                ASSET_D_2D_FRAMEWORK_PAGE_NSC_BIN, (char*)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT
        );
        load_compressed_file_at(
                ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN,
                (char*)G2_GetBG2ScrPtr() + BG2_MAP_TOUCH_TO_SELECT_CASTLE
        );
        load_compressed_file_at(FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN, screen_map + BG1_MAP_GAMEOVER_NO_SAVE);
        return;
    }

    load_compressed_file_at(
            ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN, (char*)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT
    );
    load_compressed_file_at(ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN, screen_map);
}

bool dScStage_c::before_init_resources()
{
    return reset_faders_and_sound();
}

int is_level_tiny_huge_island_outside(int sublevel)
{
    return sublevel == SUBLEVEL_TIBI_DEKA_D || sublevel == SUBLEVEL_TIBI_DEKA_T;
}

int is_level_inside_castle(int sublevel)
{
    if (sublevel == SUBLEVEL_CASTLE_1F || sublevel == SUBLEVEL_CASTLE_B1 || sublevel == SUBLEVEL_CASTLE_2F
        || sublevel == SUBLEVEL_PLAYROOM)
        return 1;
    return 0;
}

int get_sound_group_id(int group, int sub)
{
    unsigned char v = s_stage_sound_groups[group * STAGE_SOUND_ENTRIES_PER_LEVEL];
    if (group != SUBLEVEL_BOMBHEI_MAP)
        return v;
    if (sub == 1 || sub == 4)
        return STAGE_SOUND_GROUP_BOB_STARS_1_4;
    if (sub == 2)
        return STAGE_SOUND_GROUP_BOB_STAR_2;
    return v;
}

extern "C" void unload_overlay(int ov_id);

void unload_level_overlays(int level_id)
{
    if (s_loaded_level_overlay != -1) {
        unload_overlay(s_loaded_level_overlay);
        s_loaded_level_overlay = -1;
    }
    load_or_unload_object_overlays(unload_overlay, level_id);
}

void preload_level_overlays(int level_id)
{
    load_level_overlays(level_id);
    s_level_overlays_preloaded = 1;
}

void load_level_overlays(int level)
{
    if (s_level_overlays_preloaded) {
        if (s_loaded_level_overlay != s_level_overlay_ids[level])
            OS_Terminate();
        s_level_overlays_preloaded = 0;
        return;
    }
    int ov = s_level_overlay_ids[level];
    if (ov != -1) {
        load_overlay(ov);
        s_loaded_level_overlay = ov;
    }
    load_or_unload_object_overlays(load_overlay, level);
}

void load_or_unload_object_overlays(void (*fn)(int), int idx)
{
    unsigned int i;
    if (IsVsMode())
        return;
    for (i = 0; i < NUM_ACTOR_BANK_OVERLAYS; i++) {
        if (!IsVsMode() || i == NUM_ACTOR_BANK_OVERLAYS - 1) {
            unsigned char v = s_level_actor_banks[idx][i];
            if (v != 0) {
                fn(s_actor_bank_overlay_ids[i].t[v]);
            }
        }
    }
    if (idx == SUBLEVEL_KOOPA1_BOSS || idx == SUBLEVEL_KOOPA2_BOSS || idx == SUBLEVEL_KOOPA3_BOSS) {
        fn((int)&OVERLAY_60_ID);
        return;
    }
    if (!IsVsMode()) {
        fn((int)&OVERLAY_98_ID);
    }
    fn((int)&OVERLAY_102_ID);
}

dScStage_c* d_sc_stage_c_class_init()
{
    return new dScStage_c();
}

extern "C" {
extern const u8 s_decimal_divisors[4] = {
    0x64,
    0x0a,
    0x01,
    0x00,
};
extern const u8 s_character_exit_wipes[308] = {
    0x00, 0x01, 0x02, 0x03, 0xc3, 0x00, 0x83, 0x01, 0x6e, 0x01, 0x76, 0x01, 0x65, 0x02, 0x71, 0x02, 0x6c,
    0x02, 0x7b, 0x02, 0x6a, 0x02, 0x7b, 0x02, 0x00, 0xd0, 0x07, 0x00, 0x00, 0xd0, 0x07, 0x00, 0x00, 0xd0,
    0x07, 0x00, 0x05, 0x08, 0x04, 0x08, 0x07, 0x08, 0x08, 0x08, 0x03, 0x08, 0x06, 0x08, 0xc5, 0x80, 0x00,
    0x00, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0x03, 0x08, 0x06, 0x08, 0xc5, 0x80, 0x00, 0x00,
    0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0x00, 0x00, 0x08,
    0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0xf8, 0x07,
    0xf9, 0x07, 0xfa, 0x07, 0xfb, 0x07, 0xfc, 0x07, 0xfd, 0x07, 0xfe, 0x07, 0xff, 0x07, 0x00, 0x08, 0x01,
    0x08, 0x02, 0x08, 0x00, 0x00, 0x23, 0x02, 0x0a, 0x25, 0x04, 0x09, 0x27, 0x05, 0x09, 0x27, 0x05, 0x09,
    0x2c, 0x32, 0x03, 0x2e, 0x0c, 0x04, 0x30, 0x05, 0x0b, 0x0c, 0x03, 0x00, 0x01, 0x00, 0x02, 0x00, 0x04,
    0x00, 0x08, 0x00, 0x10, 0x00, 0x20, 0x00, 0x40, 0x00, 0x80, 0x00, 0x00, 0x04, 0x00, 0x40, 0x00, 0x80,
    0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x04, 0x00, 0x08,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x40, 0x00, 0x01, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x04, 0x04, 0x00, 0x08, 0x00, 0x01,
    0x00, 0x00, 0x40, 0x02, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x40, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0xc0, 0x00, 0x40, 0x00, 0x80, 0x00,
    0x60, 0x00, 0xa0, 0x00, 0x60, 0x00, 0x00, 0x00, 0x20, 0x00, 0xe0, 0x00, 0x20, 0x00, 0x80, 0x00, 0x60,
    0x00, 0xa0, 0x00, 0x60, 0x96, 0x01, 0x97, 0x01, 0x98, 0x01, 0x99, 0x01, 0x9a, 0x01, 0x9b, 0x01, 0x9c,
    0x01, 0x9d, 0x01, 0x9e, 0x01, 0x9f, 0x01, 0xa0, 0x01, 0xa1, 0x01, 0xa2, 0x01, 0xa3, 0x01, 0xa4, 0x01,
    0xb3, 0x01,
};
extern ModelFileRef g_coin_yellow_poly4_model_file;
extern ModelFileRef g_coin_yellow_poly32_model_file;
extern ModelFileRef g_coin_red_poly4_model_file;
extern ModelFileRef g_coin_red_poly32_model_file;
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern ModelFileRef g_yoshi_egg_model_file;
extern ModelFileRef g_yoshi_cube_egg_model_file;
extern ModelFileRef g_power_star_model_file;
extern ModelFileRef g_transparent_star_model_file;
extern ModelFileRef g_number_model_file;
extern SharedFileRef* const s_stage_common_model_files[12] = {
    &g_coin_yellow_poly4_model_file, &g_coin_yellow_poly32_model_file, &g_coin_red_poly4_model_file,
    &g_coin_red_poly32_model_file,   &g_mario_cap_model_file,          &g_luigi_cap_model_file,
    &g_wario_cap_model_file,         &g_yoshi_egg_model_file,          &g_yoshi_cube_egg_model_file,
    &g_power_star_model_file,        &g_transparent_star_model_file,   &g_number_model_file,
};
extern const char g_vs_star_spawn_orders[6][12] = {
    { 0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0 }, { 0, 1, 3, 2, 4, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 2, 1, 3, 4, 0, 0, 0, 0, 0, 0, 0 }, { 0, 2, 3, 1, 4, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 3, 2, 1, 4, 0, 0, 0, 0, 0, 0, 0 }, { 0, 3, 1, 2, 4, 0, 0, 0, 0, 0, 0, 0 },
};
extern const u8 s_stage_sound_groups[156] = {
    0x03, 0x20, 0xff, 0x03, 0x20, 0xff, 0x03, 0x20, 0x39, 0x03, 0x20, 0xff, 0x03, 0x20, 0x39, 0x03,
    0x20, 0x39, 0x06, 0x21, 0x3a, 0x07, 0x22, 0x3a, 0x08, 0x23, 0x3b, 0x08, 0x23, 0x3b, 0x09, 0x24,
    0x3c, 0x09, 0x24, 0x41, 0x0a, 0x25, 0x3d, 0x0b, 0x28, 0x3e, 0x0c, 0x29, 0x3f, 0x0c, 0x29, 0x3f,
    0x0d, 0x2a, 0x3f, 0x0e, 0x2a, 0x3e, 0x0f, 0x2b, 0x3b, 0x10, 0x2d, 0x3c, 0x10, 0x2d, 0x3e, 0x11,
    0x2e, 0x3e, 0x12, 0x2f, 0x3a, 0x12, 0x2f, 0x41, 0x13, 0x30, 0x3a, 0x13, 0x30, 0x3a, 0x14, 0x30,
    0x3e, 0x15, 0x31, 0x41, 0x16, 0x32, 0x41, 0x18, 0x26, 0x41, 0x19, 0x26, 0x3b, 0x17, 0x26, 0x41,
    0x1d, 0x26, 0x41, 0x1c, 0x26, 0x3e, 0x20, 0x26, 0x41, 0x1a, 0x27, 0x40, 0x1b, 0x27, 0x42, 0x1e,
    0x2c, 0x40, 0x1f, 0x2c, 0x42, 0x21, 0x33, 0x40, 0x22, 0x33, 0x43, 0x03, 0x20, 0xff, 0x23, 0x34,
    0x41, 0x24, 0x35, 0x44, 0x28, 0x37, 0x3e, 0x28, 0x37, 0xff, 0x29, 0x37, 0x3d, 0x29, 0x37, 0xff,
    0x2a, 0x37, 0x3c, 0x2a, 0x37, 0xff, 0x03, 0x20, 0x39, 0x03, 0x20, 0xff,
};
extern const OvTbl s_actor_bank_overlay_ids[7] = {
    { { 0, 62, 63, 64, 65, 66, 67 } }, { { 0, 69, 70, 71, 72, 73, 74 } }, { { 0, 77, 78, 79, 80, 81, 82 } },
    { { 0, 84, 85, 86, 87, 0, 0 } },   { { 0, 89, 90, 91, 92, 0, 0 } },   { { 0, 94, 95, 96, 97, 0, 0 } },
    { { 0, 100, 101, 0, 0, 0, 0 } },
};
extern const int s_level_overlay_ids[52] = {
    8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
};
extern const unsigned char s_level_actor_banks[52][7] = {
    { 0, 0, 5, 1, 4, 0, 0 }, { 1, 1, 0, 2, 1, 1, 1 }, { 2, 0, 4, 2, 1, 1, 1 }, { 2, 0, 0, 2, 1, 0, 1 },
    { 0, 0, 4, 2, 1, 0, 1 }, { 0, 0, 4, 2, 1, 0, 1 }, { 1, 1, 2, 1, 3, 2, 1 }, { 1, 0, 3, 1, 3, 1, 1 },
    { 3, 0, 0, 1, 0, 1, 1 }, { 3, 0, 0, 0, 0, 0, 0 }, { 0, 4, 5, 1, 1, 1, 1 }, { 0, 0, 0, 0, 1, 0, 1 },
    { 2, 3, 4, 1, 1, 2, 1 }, { 4, 3, 4, 1, 1, 2, 1 }, { 3, 3, 4, 1, 0, 2, 0 }, { 3, 0, 4, 0, 1, 2, 1 },
    { 1, 2, 4, 1, 4, 3, 0 }, { 5, 2, 0, 1, 3, 0, 0 }, { 3, 2, 3, 1, 2, 1, 1 }, { 3, 2, 5, 1, 0, 1, 0 },
    { 0, 0, 5, 1, 0, 0, 0 }, { 1, 2, 1, 1, 2, 0, 0 }, { 1, 2, 4, 1, 3, 1, 1 }, { 0, 0, 0, 0, 0, 0, 0 },
    { 1, 2, 1, 1, 3, 1, 1 }, { 1, 2, 0, 1, 0, 1, 1 }, { 0, 2, 0, 1, 0, 0, 0 }, { 4, 2, 1, 1, 3, 0, 0 },
    { 1, 2, 1, 1, 3, 2, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 1 }, { 0, 0, 0, 1, 0, 0, 0 },
    { 0, 2, 0, 1, 3, 2, 0 }, { 4, 0, 0, 1, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0, 0 }, { 0, 2, 0, 1, 3, 2, 0 },
    { 0, 0, 0, 0, 1, 0, 0 }, { 3, 2, 4, 1, 3, 2, 0 }, { 0, 0, 0, 0, 1, 0, 0 }, { 1, 2, 3, 1, 3, 2, 0 },
    { 0, 0, 0, 0, 1, 0, 0 }, { 0, 0, 0, 0, 4, 0, 0 }, { 1, 0, 1, 1, 0, 0, 1 }, { 1, 0, 1, 1, 0, 0, 1 },
    { 3, 0, 1, 1, 3, 0, 0 }, { 6, 6, 0, 1, 1, 0, 0 }, { 2, 3, 0, 1, 1, 0, 1 }, { 2, 0, 0, 2, 1, 0, 0 },
    { 3, 0, 5, 1, 3, 0, 0 }, { 3, 5, 0, 0, 1, 0, 0 }, { 0, 0, 4, 2, 1, 0, 1 }, { 0, 0, 0, 2, 0, 0, 1 },
};
}
