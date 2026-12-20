#pragma defer_codegen off

#include "base_types.h"
#include "game/game_mode.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "nitro/hw/io_registers.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "audio/sound_player.h"
#include "game/game_decls.h"
#include "engine/link/wireless_settings.h"
#include "game/scene/versus_entry_scene.h"
#include "engine/display/fader_brightness.h"
#include "engine/task/background_job.h"
#include "engine/heap/heap_core.h"

extern "C" void session_arm_handshake(void);
extern int g_session_state;

extern "C" void enable3_d_engines(void);
extern "C" void multiplayer_screens_set_up_display(void);
extern "C" int link_is_host(void);
extern "C" void load_text_narcs(void);
extern "C" int load_archive(int idx);
extern "C" void multiplayer_screens_load_sub_graphics(void);
extern "C" void* load_file(int handle);
extern "C" void set_bg0_offset(int a, int b);
extern "C" void set_bg2_offset(int a, int b);
extern "C" void set_bg3_offset(int a, int b);
extern "C" void set_sub_bg0_offset(int a, int b);
extern "C" void set_sub_bg2_offset(int a, int b);
extern "C" void set_sub_bg3_offset(int a, int b);
void load_font3_d(void);
extern "C" int link_get_mode(void);
extern "C" void unload_archive(int i);
extern "C" void session_start(int arg);

extern dGraph_c::callback_c* g_graph_callback;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern s32 g_frame_step;

extern dFdBrightness_c* g_scene_fader;

#include "game/scene/versus_entry_object.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_2d.h"
#include "game/framework/process_base.h"
#include "nitro/gx/gx_background_control.h"
#include "menu/message/message_screen.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "nitro/pad/pad_key_masks.h"
#include "engine/link/wireless_session.h"
#include "engine/file/archive_ids.h"

#define ENTRY_MENU_DELAY_FRAMES 20

#define ENTRY_MIN_PLAYERS              2
#define ENTRY_MAX_ROUND_WINS           99
#define ENTRY_VS_STAR_ID               2
#define ENTRY_SCREEN_CENTER_X          128
#define ENTRY_OK_ROW_Y                 168
#define ENTRY_SCREEN_MAP_BYTES         0x800
#define ENTRY_FRAME_STEP               2
#define ENTRY_FADE_MAX_BRIGHTNESS      16
#define ENTRY_BG_PRIORITY_FRONT        2
#define ENTRY_BG_PRIORITY_BACK         3
#define ENTRY_BG2_BASE_WAITING         6
#define ENTRY_BG2_BASE_ERROR           5
#define ENTRY_BG2_PAGE_OFFSET          256
#define ENTRY_RESULTS_BG_PLTT_SIZE     0x1c0
#define ENTRY_RESULTS_OBJ_PLTT_SIZE    0x140
#define ENTRY_RESULTS_SUB_OBJ_PLTT_SIZE 0x200
#define ENTRY_RESULTS_BG1_PRIORITY     2
#define ENTRY_RESULTS_LANG_CHAR_OFFSET 0x6000
#define ENTRY_SELECT_PLTT_SIZE         0xc0
#define ENTRY_SUB_BG_PLTT_FIRST_SIZE   0xe0
#define ENTRY_SUB_BG_PLTT_SECOND_SIZE  0x120

#define ENTRY_BLEND_LAYERS_SETTINGS    (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG3)
#define ENTRY_BLEND_SUB_LAYERS         (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ)
#define ENTRY_BLEND_ALL_LAYERS         0x1f
#define ENTRY_BLEND_BRIGHTNESS_DIM     5
#define ENTRY_ERROR_DIM                6

#define ENTRY_SOUND_ROW_Y              56
#define ENTRY_SOUND_ROW_PITCH          48
#define ENTRY_BACKLIGHT_ROW_Y          104
#define ENTRY_SOUND_CURSOR_X           14
#define ENTRY_SOUND_BACK_X             86
#define ENTRY_SOUND_MODE_X             172
#define ENTRY_SOUND_LEFT_ARROW_X       100
#define ENTRY_SOUND_RIGHT_ARROW_X      244
#define ENTRY_BACKLIGHT_ON_X           140
#define ENTRY_BACKLIGHT_OFF_X          204
#define ENTRY_CAPTION_X_MARGIN         8
#define ENTRY_SOUND_NUM_LABELS         2
#define ENTRY_SOUND_LABEL_TILE_ROW     6
#define ENTRY_SOUND_LABEL_TILE_COL     2
#define ENTRY_SOUND_LABEL_TILES        11
#define ENTRY_ARROW_Y_UP               172
#define ENTRY_ARROW_Y_DOWN             174
#define ENTRY_ARROW_BOB_BIT            8
#define ENTRY_ARROW_X_LEFT             64
#define ENTRY_ARROW_X_RIGHT            192

#define ENTRY_CONTROL_TEXT_Y           96
#define ENTRY_CONTROL_ROW_Y            48
#define ENTRY_CONTROL_ROW_PITCH        40
#define ENTRY_CONTROL_CURSOR_X         38
#define ENTRY_ICON_COUNT_PAIR          2
#define ENTRY_HALF_BUTTON_LEFT_X       80
#define ENTRY_HALF_BUTTON_RIGHT_X      176

#define ENTRY_TITLE_Y                  32
#define ENTRY_RESULT_TEXT_Y            96
#define ENTRY_RESULT_FIGURE_Y          136
#define ENTRY_LOSER_FIGURE_LEFT_X      108
#define ENTRY_LOSER_FIGURE_RIGHT_X     166
#define ENTRY_LOSER_FIGURE_Y           110
#define ENTRY_RESULT_FIGURE_PLTT_BASE  0xa
#define ENTRY_SCORE_ROW_Y              48
#define ENTRY_SCORE_ROW_PITCH          40
#define ENTRY_SCORE_TENS_X             206
#define ENTRY_SCORE_ONES_X             216
#define ENTRY_BLINK_FRAMES             3

#define ENTRY_COURSE_ICON_X            32
#define ENTRY_COURSE_ICON_Y            72
#define ENTRY_COURSE_ICON_PITCH        64
#define ENTRY_COURSE_MARKER_START_Y    20
#define ENTRY_PANEL_TILE_ROW           11
#define ENTRY_PANEL_TILE_COL           11
#define ENTRY_PANEL_TILES_HIGH         10
#define ENTRY_PANEL_TILES_WIDE         9
#define ENTRY_PANEL_PLTT_BASE          10
#define ENTRY_WAVE_SHIFT               10
#define ENTRY_WAVE_CENTER_Y            96
#define ENTRY_WAVE_SUB_CENTER_Y        28
#define ENTRY_QUIT_MESSAGE_FRAMES      180
#define ENTRY_SETTINGS_STEP_DELAY_FRAMES 2
#define ENTRY_DISCONNECT_RETRY_Y       72
#define ENTRY_DISCONNECT_QUIT_Y        120
#define ENTRY_ALPHA_EV1                0xc
#define ENTRY_ALPHA_EV2                4
#define ENTRY_REMOTE_PLAYERS_MASK      0xe
#define ENTRY_SOUND_GROUP              0x2b
#define PLAYER_WAIT_FIRST_HANDSHAKE    1
#define PLAYER_WAIT_HOST_SIGNAL        2
#define PLAYER_WAIT_SECOND_HANDSHAKE   3
#define ENTRY_RESUME_MESSAGE_FRAMES    120
#define ENTRY_SYNC_DELAY_FRAMES 5
#define ENTRY_MSG_MAP_POS(row) ((row) * 0x20 + 5)
#define ENTRY_MSG_FIELD_WIDTH 0xb0
#define VS_MSG_ONE_MOMENT ENTRY_MSG_MAP_POS(10)

#define ENTRY_QUIT_FRAMES                 20
#define ENTRY_RESULTS_FRAMES              600
#define ENTRY_RESULTS_SKIP_DELAY          540
#define ENTRY_RESULTS_READY_DELAY         480
#define ENTRY_MATCH_LOAD_MAX_FRAMES       240
#define ENTRY_PLAYER_SELECT_INTRO_FRAMES  180
#define ENTRY_PLAYER_WAIT_TIMEOUT         900
#define ENTRY_SYNC_TIMEOUT                2700
#define ENTRY_WAVE_PAUSE_FRAMES           120
#define ENTRY_ERROR_MUSIC_FADE_FRAMES     4

#define ENTRY_SOUND_ICON_LEFT_ARROW        0
#define ENTRY_SOUND_ICON_RIGHT_ARROW       1
#define ENTRY_SOUND_ICON_MODE              2
#define ENTRY_SOUND_ICON_BACKLIGHT_ON      3
#define ENTRY_SOUND_ICON_BACKLIGHT_OFF     4
#define ENTRY_SOUND_ICON_OK                5
#define ENTRY_SOUND_ICON_SOUND_CAPTION     6
#define ENTRY_SOUND_ICON_BACKLIGHT_CAPTION 7
#define ENTRY_SOUND_ICON_BACK              8
#define ENTRY_SOUND_NUM_ICONS              9
#define ENTRY_SOUND_ROW_SOUND              0
#define ENTRY_SOUND_ROW_BACKLIGHT          1
#define ENTRY_SOUND_ROW_OK                 2
#define ENTRY_CONTROL_ICON_OK              3
#define ENTRY_CONTROL_ICON_BACK            4
#define ENTRY_CONTROL_NUM_ICONS            5

enum EntryFileId {
    FILE_D_2D_BATTLE_BTM_RESULTS_LOSES_NSC_BIN = 0x8401,
    FILE_D_2D_BATTLE_BTM_RESULTS_NCG_BIN = 0x8402,
    FILE_D_2D_BATTLE_BTM_RESULTS_NCL_BIN = 0x8403,
    FILE_D_2D_BATTLE_BTM_RESULTS_WINS_NSC_BIN = 0x8404,
    FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NCL_BIN = 0x8406,
    FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN = 0x8407,
    FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN = 0x8409,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_NSC_BIN = 0x840a,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG2_NSC_BIN = 0x840b,
    FILE_D_2D_BATTLE_UPR_2VS_WINNER_NSC_BIN = 0x840c,
    FILE_D_2D_BATTLE_UPR_2VS_WINNER_TRANSLUCENT_NSC_BIN = 0x840d,
    FILE_D_2D_BATTLE_UPR_3VS_WINNER_NSC_BIN = 0x840e,
    FILE_D_2D_BATTLE_UPR_3VS_WINNER_TRANSLUCENT_NSC_BIN = 0x840f,
    FILE_D_2D_BATTLE_UPR_4VS_WINNER_NSC_BIN = 0x8410,
    FILE_D_2D_BATTLE_UPR_4VS_WINNER_TRANSLUCENT_NSC_BIN = 0x8411,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_NCL_BIN = 0x8412,
    FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCG_BIN = 0x8413,
    FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCL_BIN = 0x8414,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCL_BIN = 0x8415,
    FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN = 0x9801,
    FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN = 0x980b,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_FGIS_NSC_BIN = 0x980c,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa001,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ENG = 0xa002,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_E_NSC_BIN = 0xa005,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ENG = 0xa006,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ENG = 0xa008,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa401,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_FRA = 0xa402,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_F_NSC_BIN = 0xa405,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_FRA = 0xa406,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_FRA = 0xa408,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa801,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_GER = 0xa802,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_G_NSC_BIN = 0xa805,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_GER = 0xa806,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_GER = 0xa808,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac01,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ITA = 0xac02,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_I_NSC_BIN = 0xac05,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ITA = 0xac06,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ITA = 0xac08,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb001,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_SPA = 0xb002,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_S_NSC_BIN = 0xb005,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_SPA = 0xb006,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_SPA = 0xb008,
};

extern "C" int link_is_not_host(void);
extern "C" int link_get_posted_player_count(void);
extern "C" u32 load_compressed_file_at(int, void*);
int sound_play_if_not_active(int, int, int, short);

void display_message_vs(int, int, short, int);
void draw_player_name_vs(int, int, int);
extern "C" void session_stop(void);
extern "C" void session_leave(void);
extern "C" void link_release_download_play_wait_veneer(void);
void display_recruit_text_vs(void);

extern u8 g_linked_player_count;
extern OamEntry* g_language_obj_sprites[];
extern dScEntry_c::VsStepSet s_entry_player_sync_steps;
extern dScEntry_c::StepProc s_entry_player_sync_behavior_step;
extern dScEntry_c::VsStepSet s_entry_solo_start_steps;
extern dScEntry_c::VsStepSet s_entry_quit_confirm_steps;
extern OamEntry* s_recruit_text_sprites_by_language[];
extern u8 g_session_disconnect_bits;
extern u8 g_session_slot_present[];
extern dScEntry_c::VsStepSet s_entry_solo_confirm_steps;
extern dScEntry_c::VsStepSet s_entry_session_start_steps;

extern "C" int link_is_load_signal_raised(void);
extern "C" int async_job_is_done(void);
extern "C" void link_drop_load_request(void);
extern unsigned char entry_course_load_started;
void preload_level_overlays(int level);
extern "C" void link_raise_load_request();
extern u8 g_match_player_count;
extern s8 s_vs_course_sublevels[4];
extern u8 g_game_mode;
extern u8 g_vs_course_index;

extern dScEntry_c::VsStepSet s_entry_control_settings_steps;
extern dScEntry_c::VsStepSet s_entry_sound_settings_steps;
extern struct OamEntry s_course_select_title_sprite[];

extern s8 g_num_stage_stars[];
extern s16 g_num_coins[];
extern u8 g_vs_round_winners[];
extern u8 g_vs_round_wins[];
extern u8 g_session_player_count;
extern u8 g_session_disconnect_bits;
extern char g_debug_settings[];
extern u8 g_backlight_enabled;
extern PadSample g_pad_data[];
extern PadInputState g_controller_inputs[];
extern int s_results_top_char_files[];
extern int s_results_bottom_char_files[];
extern int s_course_player_select_char_files[];
extern int s_option_screen_files[];
extern int s_play_mode_select_screen_files[];
extern int* s_controller_mode_texts_by_language[];
extern OamEntry* s_lose_text_sprites_by_language[];
extern OamEntry* s_win_text_sprites_by_language[];
typedef struct {
    const SpriteAnimFrame* frames;
    s32 count;
} entry_anim;

extern OamEntry s_selection_cursor_sprite[];
extern OamEntry s_digit_sprite[];
extern OamEntry s_results_title_sprite[];
extern entry_anim s_winner_oam_anim0;
extern entry_anim s_winner_oam_anim1;
extern entry_anim s_winner_oam_anim2;
extern int s_loser_oam_anim0;
extern int s_loser_oam_anim1;
extern int s_loser_oam_anim2;
extern int s_loser_oam_anim3;
extern void* g_language_obj_graphics[];
extern fBase_c* g_current_scene;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern "C" int get_language_index(void);
extern "C" void set_bg1_offset(int a, int b);
void clear_text_layer_vs(int sub);
void display_winner_text_vs(int a);
extern "C" int session_get_slot_of_rank(int val);
extern "C" void multiplayer_screens_load_main_graphics(void);
extern "C" void decompress_lz16(void* src, void* dst);
extern "C" int get_sound_mode(void);
extern "C" void set_sound_mode(int mode);
extern "C" void turn_backlight_on(void);
extern "C" void turn_backlight_off(void);
void set_controller_mode(unsigned char mode);
void display_control_settings_text_vs(int message_id);
extern "C" void unload_overlay(int id);
extern "C" void session_rank_present_players(void);
void oam_animation_draw(SpriteAnimation* dst, int a, int b);
extern "C" void oam_animation_update(SpriteAnimation* anim);
void display_player_name_vs(int screen_tile, int width_tiles, int player_slot);
void prepare_vs_mode(void);
extern "C" void load_level_no_return(int level_id, u32 entrance_id, u32 star_id, u32 load_mode);
extern u8 g_session_active;

extern dScEntry_c::VsStepSet s_entry_results_steps;
extern dScEntry_c::VsStepSet s_entry_rematch_prompt_steps;
extern dScEntry_c::VsStepSet s_entry_settings_sync_steps;
extern dScEntry_c::VsStepSet s_entry_rematch_sync_steps;
extern dScEntry_c::VsStepSet s_entry_recruit_steps;
extern dScEntry_c::VsStepSet s_entry_quit_steps;
extern const short s_left_button_x_by_language[6];

void dScEntry_c::tally_round_winners()
{
    int maximum;
    u8 b;
    int t;
    u8* stage_stars;
    int i;
    int num_items;
    u8* round_winner;

    i = 0;
    round_winner = g_vs_round_winners;
    do {
        i = i + 1;
        *round_winner = 0;
        round_winner = round_winner + 1;
    } while (i < ENTRY_MAX_PLAYERS);

    if (g_num_stage_stars[0] != 0 || g_num_stage_stars[1] != 0 || g_num_stage_stars[2] != 0
        || g_num_stage_stars[3] != 0 || g_num_coins[0] != 0 || g_num_coins[1] != 0 || g_num_coins[2] != 0
        || g_num_coins[3] != 0) {
        maximum = 0;
        i = maximum;
        round_winner = (u8*)g_num_stage_stars;
        do {
            t = (s8)*round_winner;
            i = i + 1;
            round_winner = round_winner + 1;
            if (maximum < t) {
                maximum = t & 0xff;
            }
        } while (i < ENTRY_MAX_PLAYERS);

        num_items = 0;
        stage_stars = (u8*)g_num_stage_stars;
        round_winner = g_vs_round_winners;
        i = num_items;
        do {
            t = (s8)*stage_stars;
            i = i + 1;
            stage_stars = stage_stars + 1;
            if (t >= maximum) {
                *round_winner = 1;
                num_items = num_items + 1;
            } else {
                *round_winner = 0;
            }
            round_winner = round_winner + 1;
        } while (i < ENTRY_MAX_PLAYERS);

        if (num_items >= ENTRY_MIN_PLAYERS) {
            {
                int w;
                w = 0;
                round_winner = g_vs_round_winners;
                i = w;
                do {
                    if (*round_winner != 0 && w < g_num_coins[i]) {
                        w = g_num_coins[i] & 0xff;
                    }
                    i = i + 1;
                    round_winner = round_winner + 1;
                } while (i < ENTRY_MAX_PLAYERS);

                round_winner = g_vs_round_winners;
                i = 0;
                do {
                    if (*round_winner != 0 && g_num_coins[i] < w) {
                        *round_winner = 0;
                    }
                    i = i + 1;
                    round_winner = round_winner + 1;
                } while (i < ENTRY_MAX_PLAYERS);
            }
        }

        round_winner = g_vs_round_winners;
        stage_stars = g_vs_round_wins;
        i = 0;
        do {
            if (*round_winner != 0 && *stage_stars < ENTRY_MAX_ROUND_WINS) {
                *stage_stars = *stage_stars + 1;
            }
            i = i + 1;
            round_winner = round_winner + 1;
            stage_stars = stage_stars + 1;
        } while (i < ENTRY_MAX_PLAYERS);
    }

    b = g_vs_round_wins[0];
    round_winner = &g_session_slot_present[1];
    stage_stars = &g_vs_round_wins[1];
    i = 1;
    do {
        if (*round_winner != 0) {
            if (*stage_stars > b) {
                b = *stage_stars;
            }
        }
        i = i + 1;
        round_winner = round_winner + 1;
        stage_stars = stage_stars + 1;
    } while (i < ENTRY_MAX_PLAYERS);

    round_winner = g_session_slot_present;
    stage_stars = g_vs_round_wins;
    i = 0;
    do {
        if (*round_winner != 0 && *stage_stars >= b && b != 0) {
            m_result_leader_flags[i] = 1;
        } else {
            m_result_leader_flags[i] = 0;
        }
        i = i + 1;
        round_winner = round_winner + 1;
        stage_stars = stage_stars + 1;
    } while (i < ENTRY_MAX_PLAYERS);
}

s32 dScEntry_c::init_result_resources()
{
    int k;
    void* pltt;
    s32 id0;
    s32 id1;
    int i;
    int z;
    s32 found;
    int j;
    s32 acc;
    int base;
    s32 step;
    int num_items;

    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x1000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);

    load_compressed_file_at(FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCG_BIN, G2_GetBG2CharPtr());
    pltt = load_file(FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCL_BIN);
    GX_LoadBGPltt(pltt, 0, ENTRY_RESULTS_BG_PLTT_SIZE);
    deallocate(pltt);

    num_items = g_session_player_count;
    if (num_items == ENTRY_MIN_PLAYERS) {
        id0 = FILE_D_2D_BATTLE_UPR_2VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_2VS_WINNER_TRANSLUCENT_NSC_BIN;
    } else if (num_items == ENTRY_MAX_PLAYERS - 1) {
        id0 = FILE_D_2D_BATTLE_UPR_3VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_3VS_WINNER_TRANSLUCENT_NSC_BIN;
    } else {
        id0 = FILE_D_2D_BATTLE_UPR_4VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_4VS_WINNER_TRANSLUCENT_NSC_BIN;
    }
    load_compressed_file_at(id0, G2_GetBG1ScrPtr());
    load_compressed_file_at(id1, G2_GetBG2ScrPtr());

    i = 0;
    if (num_items > 0) {
        z = i;
        do {
            set_slot_border_palette(i, z);
            i = i + 1;
        } while (i < num_items);
    }

    load_compressed_file_at(s_results_top_char_files[get_language_index()], G2_GetOBJCharPtr());
    pltt = load_file(FILE_D_2D_BATTLE_UPR_RESULTS_NCL_BIN);
    GX_LoadOBJPltt(pltt, 0, ENTRY_RESULTS_OBJ_PLTT_SIZE);
    deallocate(pltt);

    G2_SetBG1Priority(ENTRY_RESULTS_BG1_PRIORITY);
    set_bg1_offset(0, 0);
    load_compressed_file_at(FILE_D_2D_BATTLE_BTM_RESULTS_NCG_BIN, G2S_GetOBJCharPtr());
    load_compressed_file_at(
            s_results_bottom_char_files[get_language_index()],
            (u8*)G2S_GetOBJCharPtr() + ENTRY_RESULTS_LANG_CHAR_OFFSET
    );
    pltt = load_file(FILE_D_2D_BATTLE_BTM_RESULTS_NCL_BIN);
    GXS_LoadOBJPltt(pltt, 0, ENTRY_RESULTS_SUB_OBJ_PLTT_SIZE);
    deallocate(pltt);

    tally_round_winners();

    found = -1;
    if (g_vs_round_winners[get_local_player_id()] != 0) {
        found = get_local_player_id();
    } else {
        j = 0;
        do {
            if (g_vs_round_winners[(u8)j] != 0) {
                found = j;
                break;
            }
            j = j + 1;
        } while (j < ENTRY_MAX_PLAYERS);
    }
    if (found >= 0) {
        DialogMessage::display_winner_text_vs((s8)(u8)found);
    } else {
        DialogMessage::clear_text_layer_vs(1);
    }

    k = 0;
    if (num_items > 0) {
        acc = k;
        step = (ENTRY_MAX_PLAYERS - num_items) * 0x20 + 0xa0;
        base = (ENTRY_MAX_PLAYERS - num_items) * 0x40 + 0xa5;
        do {
            unsigned char ch = session_get_slot_of_rank(k);
            DialogMessage::draw_player_name_vs((unsigned short)(base + acc), (signed char)ch, 1);
            k = k + 1;
            acc = acc + step;
        } while (k < num_items);
    }

    set_steps(&s_entry_results_steps);
    m_ent_obj = (dEntObj_c*)dBase_c::spawn(PROFILE_ENTRY_OBJECT, g_current_scene, ENT_OBJ_RESULTS, 0);
    return 1;
}

enum EntryAssetId {
    ASSET_D_2D_BATTLE_FRAMEWORK_GAMESTART_P_NSC_BIN = 0x025e
};

s32 dScEntry_c::init_entry_resources()
{
    void* pltt;
    int mode;

    if (create_param != ENTRY_START_NEW || link_is_host() != 0) {
        multiplayer_screens_load_main_graphics();
        if (link_is_host() != 0) {
            load_compressed_file_at(ASSET_D_2D_BATTLE_FRAMEWORK_GAMESTART_P_NSC_BIN, G2S_GetBG2ScrPtr());
        }
        decompress_lz16(g_language_obj_graphics[get_language_index()], G2S_GetOBJCharPtr());
    }
    load_compressed_file_at(s_course_player_select_char_files[get_language_index()], G2_GetOBJCharPtr());

    pltt = load_file(FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_NCL_BIN);
    GX_LoadOBJPltt(pltt, 0, ENTRY_SELECT_PLTT_SIZE);
    deallocate(pltt);

    pltt = load_file(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN);
    GX_LoadBGPltt(pltt, 0, ENTRY_SELECT_PLTT_SIZE);
    deallocate(pltt);

    m_step_delay = 0;
    m_icon_count = 0;

    if (create_param == ENTRY_START_NEW) {
        if (link_get_mode() == LINK_MODE_LOCAL) {
            session_start(SESSION_NONE);
            set_steps(&s_entry_recruit_steps);
        } else {
            set_steps(&entry_player_select_intro_steps);
        }
        reset_match_records();
        mode = ENT_OBJ_PLAYER_SELECT;
    } else {
        set_steps(&entry_course_select_steps);
        mode = ENT_OBJ_COURSE_SELECT;
    }

    m_ent_obj = (dEntObj_c*)dBase_c::spawn(PROFILE_ENTRY_OBJECT, g_current_scene, mode, 0);
    return 1;
}

void dScEntry_c::leave_settings()
{
    if (g_session_state) {
        change_steps_after_delay(&s_entry_settings_sync_steps, ENTRY_MENU_DELAY_FRAMES);
    } else {
        change_steps_after_delay(&entry_course_select_steps, ENTRY_MENU_DELAY_FRAMES);
    }
}

void dScEntry_c::start_match()
{
    prepare_vs_mode();
    u8 course = g_vs_course_index;
    load_level_no_return(s_vs_course_sublevels[course], 0, ENTRY_VS_STAR_ID, 0);
    Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
    g_session_active = 1;
}

int dScEntry_c::are_players_ready_for_rematch()
{
    int i;
    for (i = 0; i < ENTRY_MAX_PLAYERS; i++) {
        if (g_session_slot_present[i]) {
            int r = is_player_ready_for_rematch(i);
            if (!r)
                return 0;
        }
    }
    return 1;
}

int dScEntry_c::are_players_ready()
{
    int player = 0;
    u8* active = g_session_slot_present;
    for (;;) {
        if (*active != 0) {
            int ready = is_player_ready(player);
            if (ready == 0)
                return 0;
        }
        ++player;
        ++active;
        if (player >= ENTRY_MAX_PLAYERS)
            break;
    }
    return 1;
}

int dScEntry_c::check_menu_confirm(int player)
{
    u16 pressed;
    if (player >= 0)
        pressed = g_pad_data[player].pressed;
    else
        pressed = g_pad_data[get_local_player_id()].pressed;
    if (pressed != 0) {
        if (pressed & (PAD_BUTTON_SELECT | PAD_BUTTON_START))
            return 1;
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    }
    return 0;
}

void dScEntry_c::reset_match_records()
{
    int i;
    for (i = 0; i < ENTRY_MAX_PLAYERS; i++) {
        g_vs_round_winners[i] = 0;
        g_vs_round_wins[i] = 0;
    }
    g_vs_course_index = 0;
}

void dScEntry_c::update_settings_sync()
{
    if (is_go_signal_raised()) {
        clear_local_player_ready();
        clear_go_signal();
        G2_BlendNone();
        change_steps_after_delay(&entry_course_select_steps, ENTRY_SYNC_DELAY_FRAMES);
        return;
    }
    int a = link_is_host();
    if (a == 0)
        return;
    int b = are_players_ready();
    if (b == 0)
        return;
    raise_go_signal();
}

void dScEntry_c::enter_settings_sync()
{
    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
    s_entry_graph_callback.set_bg2_screen_base(ENTRY_BG2_BASE_WAITING);
    DialogMessage::display_message_vs(VS_MSG_ONE_MOMENT, ENTRY_MSG_FIELD_WIDTH, 0x1d, -1);
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    m_icon_count = 0;
    set_local_player_ready();
    sound_play_bank2_2_d(NCS_SE_BTL_ONE_MOMENT_PLEASE);
}

void dScEntry_c::render_sound_settings()
{
    unsigned char idx = m_selected_icon;
    int cursor_x, cursor_y;
    if (idx < ENTRY_SOUND_ROW_OK) {
        cursor_y = (short)(idx * ENTRY_SOUND_ROW_PITCH + ENTRY_SOUND_ROW_Y);
        cursor_x = ENTRY_SOUND_CURSOR_X;
    } else {
        int j = get_language_index();
        cursor_x = s_left_button_x_by_language[j];
        cursor_y = ENTRY_OK_ROW_Y;
    }
    g_oam::render_sub(s_selection_cursor_sprite, cursor_x, cursor_y);

    m_step_work[1] += 1;
    int arrow_y = (m_step_work[1] & ENTRY_ARROW_BOB_BIT) ? ENTRY_ARROW_Y_UP : ENTRY_ARROW_Y_DOWN;
    g_oam::render(
            false, g_oam::g_bouncing_arrow, ENTRY_ARROW_X_LEFT, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
    );
    g_oam::render(
            false, g_oam::g_bouncing_arrow, ENTRY_SCREEN_CENTER_X, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
    );
    g_oam::render(
            false, g_oam::g_bouncing_arrow, ENTRY_ARROW_X_RIGHT, arrow_y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
    );
}

void dScEntry_c::update_sound_settings()
{
    int w = get_local_player_id();
    int dir;
    u16 flags;

    if (m_icons[ENTRY_SOUND_ICON_OK].touch_area_update(-1) != 0
        || m_icons[ENTRY_SOUND_ICON_BACK].touch_area_update(-1) != 0
        || ((flags = g_pad_data[w].pressed) & PAD_BUTTON_START) != 0 || (flags & PAD_BUTTON_SELECT) != 0
        || (check_menu_confirm(-1) != 0 && m_selected_icon == ENTRY_SOUND_ROW_OK)) {
        m_icons[ENTRY_SOUND_ICON_OK].select();
        m_selected_icon = ENTRY_SOUND_ROW_OK;
        leave_settings();
        sound_play_bank2_2_d(NCS_SE_BTL_OPT_DECIDE);
    } else {
        dir = 0;
        if (m_icons[ENTRY_SOUND_ICON_MODE].m_ready != 0) {
            if (m_icons[ENTRY_SOUND_ICON_MODE].touch_area_update(-1) != 0
                || m_icons[ENTRY_SOUND_ICON_RIGHT_ARROW].touch_area_update(-1) != 0
                || m_icons[ENTRY_SOUND_ICON_SOUND_CAPTION].touch_area_update(-1) != 0) {
                m_selected_icon = ENTRY_SOUND_ROW_SOUND;
                dir = 1;
            } else if (m_icons[ENTRY_SOUND_ICON_LEFT_ARROW].touch_area_update(-1) != 0) {
                m_selected_icon = dir;
                dir = -1;
            } else if (check_menu_confirm(-1) != 0) {
                if (m_selected_icon == ENTRY_SOUND_ROW_SOUND)
                    dir = 1;
            }
            if (dir != 0 && m_selected_icon == ENTRY_SOUND_ROW_SOUND) {
                int mode = get_sound_mode();
                unsigned newmode;
                if (dir > 0) {
                    if (mode == NUM_SOUND_MODES - 1)
                        newmode = 0;
                    else
                        newmode = (mode + 1) & 0xff;
                    m_icons[ENTRY_SOUND_ICON_RIGHT_ARROW].m_on = 0;
                    m_icons[ENTRY_SOUND_ICON_RIGHT_ARROW].press();
                } else {
                    if (mode == 0)
                        newmode = NUM_SOUND_MODES - 1;
                    else
                        newmode = (mode - 1) & 0xff;
                    m_icons[ENTRY_SOUND_ICON_LEFT_ARROW].m_on = 0;
                    m_icons[ENTRY_SOUND_ICON_LEFT_ARROW].press();
                }
                set_sound_mode(newmode);
                DialogMessage::display_options_menu_text_vs((get_sound_mode() + VS_MSG_SOUND_MODES));
                m_icons[ENTRY_SOUND_ICON_MODE].select();
                sound_play_bank2_2_d(NCS_SE_SYS_OPTION_SOUNDMODE);
            }
        }
        if (m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].m_ready != 0
            && m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].m_ready != 0) {
            if ((check_menu_confirm(-1) != 0 && m_selected_icon == ENTRY_SOUND_ROW_BACKLIGHT)
                || m_icons[ENTRY_SOUND_ICON_BACKLIGHT_CAPTION].touch_area_update(-1) != 0) {
                dir = 1;
                m_selected_icon = ENTRY_SOUND_ROW_BACKLIGHT;
                if (m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].m_on == 0)
                    dir = -1;
            }
            if (m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].touch_area_update(-1) != 0
                || (dir < 0 && m_selected_icon == ENTRY_SOUND_ROW_BACKLIGHT)) {
                turn_backlight_on();
                m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].select();
                m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].m_on = 0;
                m_selected_icon = ENTRY_SOUND_ROW_BACKLIGHT;
                sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACKLIGHT);
            } else if (m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].touch_area_update(-1) != 0
                       || (dir > 0 && m_selected_icon == ENTRY_SOUND_ROW_BACKLIGHT)) {
                turn_backlight_off();
                m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].m_on = 0;
                m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].select();
                m_selected_icon = ENTRY_SOUND_ROW_BACKLIGHT;
                sound_play_bank2_2_d(NCS_SE_SYS_OPTION_BACKLIGHT);
            }
        }
    }

    {
        int i;
        for (i = 0; i < ENTRY_SOUND_NUM_LABELS; i++) {
            u16* p = static_cast<u16*>(G2S_GetBG2ScrPtr())
                    + ENTRY_SOUND_LABEL_TILE_ROW * ENTRY_SCR_WIDTH_TILES + ENTRY_SOUND_LABEL_TILE_COL
                    + i * ENTRY_SOUND_LABEL_TILE_ROW * ENTRY_SCR_WIDTH_TILES;
            int pal = (i == m_selected_icon) ? ENTRY_PLTT_LABEL_SELECTED : ENTRY_PLTT_LABEL_NORMAL;
            int j;
            for (j = 0; j < ENTRY_SOUND_LABEL_TILES; j++, p++) {
                *p = (*p & ENTRY_SCR_NO_PALETTE) | pal;
                p[ENTRY_SCR_WIDTH_TILES] = (p[ENTRY_SCR_WIDTH_TILES] & ENTRY_SCR_NO_PALETTE) | pal;
            }
        }
    }
}

void dScEntry_c::enter_sound_settings()
{
    s_entry_graph_callback.queue_bg2_screen(load_file(s_option_screen_files[get_language_index()]));

    DialogMessage::display_options_menu_text_vs((get_sound_mode() + VS_MSG_SOUND_MODES));

    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    G2_SetBlendBrightness(ENTRY_BLEND_LAYERS_SETTINGS, ~ENTRY_BLEND_BRIGHTNESS_DIM);

    m_selected_icon = 0;

    m_icons[ENTRY_SOUND_ICON_SOUND_CAPTION].place_at(
            ENTRY_ICON_SOUND_CAPTION,
            0,
            s_sound_caption_half_extents_by_language[get_language_index()].w + ENTRY_CAPTION_X_MARGIN,
            ENTRY_SOUND_ROW_Y
    );
    m_icons[ENTRY_SOUND_ICON_BACKLIGHT_CAPTION].place_at(
            ENTRY_ICON_BACKLIGHT_CAPTION,
            0,
            s_backlight_caption_half_extents_by_language[get_language_index()].w + ENTRY_CAPTION_X_MARGIN,
            ENTRY_BACKLIGHT_ROW_Y
    );
    m_icons[ENTRY_SOUND_ICON_BACK].place_at(ENTRY_ICON_LEFT_BUTTON, 0, ENTRY_SOUND_BACK_X, ENTRY_OK_ROW_Y);
    m_icons[ENTRY_SOUND_ICON_MODE].place_at(ENTRY_ICON_SOUND_MODE, 0, ENTRY_SOUND_MODE_X, ENTRY_SOUND_ROW_Y);
    m_icons[ENTRY_SOUND_ICON_LEFT_ARROW].place_at(
            ENTRY_ICON_LEFT_ARROW, 0, ENTRY_SOUND_LEFT_ARROW_X, ENTRY_SOUND_ROW_Y
    );
    m_icons[ENTRY_SOUND_ICON_RIGHT_ARROW].place_at(
            ENTRY_ICON_RIGHT_ARROW, 0, ENTRY_SOUND_RIGHT_ARROW_X, ENTRY_SOUND_ROW_Y
    );

    m_icons[ENTRY_SOUND_ICON_MODE].m_on = 1;

    m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].place_at(
            ENTRY_ICON_BACKLIGHT_SWITCH, 0, ENTRY_BACKLIGHT_ON_X, ENTRY_BACKLIGHT_ROW_Y
    );
    m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].place_at(
            ENTRY_ICON_BACKLIGHT_SWITCH, 0, ENTRY_BACKLIGHT_OFF_X, ENTRY_BACKLIGHT_ROW_Y
    );

    if (g_backlight_enabled != 0)
        m_icons[ENTRY_SOUND_ICON_BACKLIGHT_ON].m_on = 1;
    else
        m_icons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].m_on = 1;

    m_icons[ENTRY_SOUND_ICON_OK].place_at(ENTRY_ICON_CENTER_BUTTON, 0, ENTRY_SCREEN_CENTER_X, ENTRY_OK_ROW_Y);

    m_icon_count = ENTRY_SOUND_NUM_ICONS;

    clear_local_player_ready();
}

#undef SH

void dScEntry_c::render_control_settings()
{
    int* tbl = s_controller_mode_texts_by_language[get_language_index()];
    OamEntry* attr = (OamEntry*)tbl[m_step_work[0]];
    g_oam::render(
            false, attr, ENTRY_SCREEN_CENTER_X, ENTRY_CONTROL_TEXT_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1
    );

    int cursor_x, cursor_y;
    unsigned char idx = m_selected_icon;
    if (idx < ENTRY_CONTROL_ICON_OK) {
        cursor_y = (short)(idx * ENTRY_CONTROL_ROW_PITCH + ENTRY_CONTROL_ROW_Y);
        cursor_x = ENTRY_CONTROL_CURSOR_X;
    } else {
        int j = get_language_index();
        cursor_x = s_left_button_x_by_language[j];
        cursor_y = ENTRY_OK_ROW_Y;
    }
    g_oam::render_sub(s_selection_cursor_sprite, cursor_x, cursor_y);
}

void dScEntry_c::update_control_settings()
{
    int w = get_local_player_id();

    if (m_icons[ENTRY_CONTROL_ICON_OK].touch_area_update(-1) != 0
        || m_icons[ENTRY_CONTROL_ICON_BACK].touch_area_update(-1) != 0
        || (g_pad_data[w].pressed & PAD_BUTTON_START) != 0 || (g_pad_data[w].pressed & PAD_BUTTON_SELECT) != 0
        || (check_menu_confirm(-1) != 0 && m_selected_icon == ENTRY_CONTROL_ICON_OK)) {
        int i;
        for (i = 0; i <= CONTROLLER_MODE_DUAL_HAND; i++) {
            if (m_icons[i].m_on != 0) {
                set_controller_mode(i);
                post_controller_mode(w, i);
            }
        }
        m_icons[ENTRY_CONTROL_ICON_OK].select();
        m_selected_icon = ENTRY_CONTROL_ICON_OK;
        leave_settings();
        sound_play_bank2_2_d(NCS_SE_BTL_KEY_DECIDE);
        return;
    }

    if (m_icons[CONTROLLER_MODE_STANDARD].touch_area_update(-1) != 0
        || (check_menu_confirm(-1) != 0 && m_selected_icon == CONTROLLER_MODE_STANDARD)) {
        m_selected_icon = CONTROLLER_MODE_STANDARD;
        if (m_icons[CONTROLLER_MODE_STANDARD].m_on != 0) {
            set_controller_mode(CONTROLLER_MODE_STANDARD);
            post_controller_mode(w, CONTROLLER_MODE_STANDARD);
            leave_settings();
            sound_play_bank2_2_d(NCS_SE_BTL_KEY_DECIDE);
        } else {
            m_icons[CONTROLLER_MODE_TOUCH].m_on = 0;
            m_icons[CONTROLLER_MODE_DUAL_HAND].m_on = 0;
            m_step_work[0] = m_selected_icon;
            set_bg2_offset(0, 0);
            sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
        }
        m_icons[CONTROLLER_MODE_STANDARD].select();
        return;
    }

    if (m_icons[CONTROLLER_MODE_TOUCH].touch_area_update(-1) != 0
        || (check_menu_confirm(-1) != 0 && m_selected_icon == CONTROLLER_MODE_TOUCH)) {
        m_selected_icon = CONTROLLER_MODE_TOUCH;
        if (m_icons[CONTROLLER_MODE_TOUCH].m_on != 0) {
            set_controller_mode(CONTROLLER_MODE_TOUCH);
            post_controller_mode(w, CONTROLLER_MODE_TOUCH);
            leave_settings();
            sound_play_bank2_2_d(NCS_SE_BTL_KEY_DECIDE);
        } else {
            m_icons[CONTROLLER_MODE_STANDARD].m_on = 0;
            m_icons[CONTROLLER_MODE_DUAL_HAND].m_on = 0;
            m_step_work[0] = m_selected_icon;
            set_bg2_offset(ENTRY_BG2_PAGE_OFFSET, 0);
            sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
        }
        m_icons[CONTROLLER_MODE_TOUCH].select();
        return;
    }

    if (m_icons[CONTROLLER_MODE_DUAL_HAND].touch_area_update(-1) != 0
        || (check_menu_confirm(-1) != 0 && m_selected_icon == CONTROLLER_MODE_DUAL_HAND)) {
        m_selected_icon = CONTROLLER_MODE_DUAL_HAND;
        if (m_icons[CONTROLLER_MODE_DUAL_HAND].m_on != 0) {
            set_controller_mode(CONTROLLER_MODE_DUAL_HAND);
            post_controller_mode(w, CONTROLLER_MODE_DUAL_HAND);
            leave_settings();
            sound_play_bank2_2_d(NCS_SE_BTL_KEY_DECIDE);
        } else {
            m_icons[CONTROLLER_MODE_STANDARD].m_on = 0;
            m_icons[CONTROLLER_MODE_TOUCH].m_on = 0;
            m_step_work[0] = m_selected_icon;
            set_bg2_offset(0, ENTRY_BG2_PAGE_OFFSET);
            sound_play_bank2_2_d(NCS_SE_SYS_KEY_SELECT);
        }
        m_icons[CONTROLLER_MODE_DUAL_HAND].select();
        return;
    }
}

void dScEntry_c::enter_control_settings()
{
    int i;
    int r;
    int y;
    icon_c* icon;

    i = 0;
    icon = m_icons;
    y = ENTRY_CONTROL_ROW_Y;
    m_selected_icon = g_controller_inputs[g_active_player_slot].mode;

    for (; i <= CONTROLLER_MODE_DUAL_HAND; i++) {
        icon->place_at(ENTRY_ICON_OPTION_ROW, 0, ENTRY_SCREEN_CENTER_X, y);
        y += ENTRY_CONTROL_ROW_PITCH;
        icon++;
    }

    m_icons[m_selected_icon].m_on = 1;

    m_icons[ENTRY_CONTROL_ICON_OK].place_at(ENTRY_ICON_CENTER_BUTTON, 0, ENTRY_SCREEN_CENTER_X, ENTRY_OK_ROW_Y);

    r = get_language_index();
    m_icons[ENTRY_CONTROL_ICON_BACK].place_at(
            ENTRY_ICON_LEFT_BUTTON, 0, s_left_button_x_by_language[r], ENTRY_OK_ROW_Y
    );

    m_icon_count = ENTRY_CONTROL_NUM_ICONS;
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);

    r = get_language_index();
    s_entry_graph_callback.queue_bg2_screen(load_file(s_play_mode_select_screen_files[r]));

    if (m_selected_icon == CONTROLLER_MODE_STANDARD)
        set_bg2_offset(0, 0);
    else if (m_selected_icon == 1)
        set_bg2_offset(ENTRY_BG2_PAGE_OFFSET, 0);
    else
        set_bg2_offset(0, ENTRY_BG2_PAGE_OFFSET);

    DialogMessage::display_control_settings_text_vs(5);
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    G2_SetBlendBrightness(ENTRY_BLEND_LAYERS_SETTINGS, ~ENTRY_BLEND_BRIGHTNESS_DIM);

    m_step_work[0] = m_selected_icon;
    clear_local_player_ready();
}

void dScEntry_c::enter_quit_message()
{
    g_main_screen_layers
            = g_main_screen_layers & ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    g_sub_screen_layers = g_sub_screen_layers & (~DISPLAY_LAYER_BG0);
    s_entry_graph_callback.set_bg2_screen_base(ENTRY_BG2_BASE_WAITING);
    DialogMessage::display_message_vs(VS_MSG_ONE_MOMENT, ENTRY_MSG_FIELD_WIDTH, 0x17, -1);
    g_sub_screen_layers = g_sub_screen_layers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    m_icon_count = 0;
    G2_SetBlendBrightness(ENTRY_BLEND_ALL_LAYERS, ~ENTRY_BLEND_BRIGHTNESS_DIM);
    m_step_delay = ENTRY_SETTINGS_STEP_DELAY_FRAMES;
}

void dScEntry_c::update_quit()
{
    m_step_delay -= g_frame_step;
    if (m_step_delay > 0)
        return;
    dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
    Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
    g_session_active = 1;
}

void dScEntry_c::enter_quit()
{
    g_main_screen_layers &= ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    m_step_delay = ENTRY_QUIT_FRAMES;
    unload_overlay((int)&OVERLAY_100_ID);
    unload_overlay((int)&OVERLAY_102_ID);
}

static inline unsigned is_entry_profile(dScEntry_c* scene)
{
    unsigned dok = (scene->actor_id_value == PROFILE_ENTRY);
    return dok;
}

void dScEntry_c::update_quit_confirm()
{
    int id;

    id = get_local_player_id();
    if (m_icons[0].touch_area_update(id) != 0 || (check_menu_confirm(id) != 0 && m_selected_icon == 0)) {
        m_icons[1].m_on = 0;
        m_icons[0].select();
        if (link_is_host() != 0 && is_entry_profile(this)) {
            change_steps_after_delay(&s_entry_quit_steps, ENTRY_MENU_DELAY_FRAMES);
        } else {
            session_leave();
            change_steps_after_delay(&s_entry_quit_message_steps, ENTRY_MENU_DELAY_FRAMES);
        }
        sound_play_bank2_2_d(NCS_SE_SYS_TITLE_RETBUTTON);
        return;
    }
    if (m_icons[1].touch_area_update(id) == 0) {
        if (check_menu_confirm(id) == 0)
            return;
        if (m_selected_icon != 1)
            return;
    }
    m_icons[0].m_on = 0;
    m_icons[1].select();
    if (is_entry_profile(this)) {
        change_steps_after_delay(&s_entry_recruit_steps, ENTRY_MENU_DELAY_FRAMES);
        session_start(SESSION_RANK_PLAYERS);
    } else {
        change_steps_after_delay(&s_entry_rematch_prompt_steps, ENTRY_MENU_DELAY_FRAMES);
    }
    sound_play_bank2_2_d(NCS_SE_SYS_MENU_DECIDE);
}

static inline int is_entry_scene(const dScEntry_c* scene)
{
    return scene->actor_id_value == PROFILE_ENTRY;
}

static inline int is_result_scene(const dScEntry_c* scene)
{
    return scene->actor_id_value == PROFILE_RESULT;
}

void dScEntry_c::enter_quit_confirm()
{
    void* fh;

    g_sub_screen_layers = g_sub_screen_layers & ~DISPLAY_LAYER_BG0;
    if (is_entry_scene(this)) {
        DialogMessage::display_dont_save_text_vs(0x19);
    } else {
        g_sub_screen_layers = g_sub_screen_layers & ~DISPLAY_LAYER_BG2;
        fh = load_file(FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN);
        s_entry_graph_callback.queue_bg2_screen(fh);
        DialogMessage::display_dont_save_text_vs(0x16);
        g_sub_screen_layers = g_sub_screen_layers | DISPLAY_LAYER_BG2;
        m_render_step = s_entry_rematch_prompt_steps.m_render_slot;
    }
    g_sub_screen_layers = g_sub_screen_layers | DISPLAY_LAYER_BG0;
    m_icon_count = ENTRY_ICON_COUNT_PAIR;
    m_selected_icon = 1;
    m_icons[0].place_at(ENTRY_ICON_HALF_BUTTON, 0, ENTRY_HALF_BUTTON_LEFT_X, ENTRY_OK_ROW_Y);
    m_icons[1].place_at(ENTRY_ICON_HALF_BUTTON, 0, ENTRY_HALF_BUTTON_RIGHT_X, ENTRY_OK_ROW_Y);
}

void dScEntry_c::update_rematch_sync()
{
    if (g_session_disconnect_bits != 0) {
        clear_local_player_ready_for_rematch();
        handle_player_disconnect(&s_entry_rematch_sync_steps);
        return;
    }
    if (is_go_signal_raised()) {
        clear_local_player_ready_for_rematch();
        clear_go_signal();
        session_rank_present_players();
        g_main_screen_layers
                = g_main_screen_layers & ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
        m_disconnect_hide_mask = 0;
        m_render_step = 0;
        dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_REMATCH, FADE_COLOR_BLACK);
        g_session_active = 1;
        return;
    }
    if (link_is_host() == 0)
        return;
    if (are_players_ready_for_rematch() == 0)
        return;
    raise_go_signal();
}

void dScEntry_c::enter_rematch_sync()
{
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
    s_entry_graph_callback.set_bg2_screen_base(ENTRY_BG2_BASE_WAITING);
    DialogMessage::display_message_vs(VS_MSG_ONE_MOMENT, ENTRY_MSG_FIELD_WIDTH, 0x1d, -1);
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    m_icon_count = 0;
    if (g_session_disconnect_bits == 0) {
        set_local_player_ready_for_rematch();
    }
    clear_local_player_ready();
    sound_play_bank2_2_d(NCS_SE_BTL_ONE_MOMENT_PLEASE);
}

void dScEntry_c::render_win_counts()
{
    int count = g_session_player_count;
    int d = ENTRY_MAX_PLAYERS - count;
    int y_base = d * 16 + ENTRY_SCORE_ROW_Y;
    int stride = d * 8 + ENTRY_SCORE_ROW_PITCH;
    int num_items, tens;
    int i = 0;

    if (count > 0) {
        int y_off = 0;

        do {
            int* p;

            num_items = *(int*)(g_debug_settings + DEBUG_SETTINGS_WIN_COUNT_ADD)
                    + g_vs_round_wins[session_get_slot_of_rank(i)];
            num_items = num_items % ENTRY_SCORE_MODULUS;
            tens = num_items / ENTRY_SCORE_BASE;
            if (tens != 0) {
                p = (int*)g_oam::render(
                        false, s_digit_sprite, ENTRY_SCORE_TENS_X, y_base + y_off, 8, -1, FX32_ONE, 0
                );
                if (p != 0) {
                    int* q = (p + 1);
                    int val = *q;
                    *q = (val & ~ENTRY_OAM_TILE_MASK)
                            | ((tens + ((u32)(val << 22) >> 22)) & ENTRY_OAM_TILE_MASK);
                }
            }
            p = (int*)g_oam::render(
                    false, s_digit_sprite, ENTRY_SCORE_ONES_X, y_base + y_off, 8, -1, FX32_ONE, 0
            );
            if (p != 0) {
                int* q = (p + 1);
                int val = *q;
                *q = (val & ~ENTRY_OAM_TILE_MASK)
                        | ((((u32)(val << 22) >> 22) + num_items % ENTRY_SCORE_BASE) & ENTRY_OAM_TILE_MASK);
            }
        } while (y_off += stride, ++i < count);
    }

    m_step_work[0]++;
    if (m_step_work[0] < ENTRY_BLINK_FRAMES)
        return;

    m_step_work[0] = 0;
    m_step_work[1] ^= 1;

    if (count <= 0)
        return;

    {
        int j = 0;
        do {
            if (g_vs_round_winners[session_get_slot_of_rank(j)] != 0)
                set_slot_border_palette(j, m_step_work[1]);
            j++;
        } while (j < count);
    }
}

void dScEntry_c::update_rematch_prompt()
{
    int id;
    if (g_session_disconnect_bits != 0) {
        handle_player_disconnect(&s_entry_rematch_prompt_steps);
        return;
    }
    id = get_local_player_id();
    if (m_icons[0].touch_area_update(id) != 0 || (check_menu_confirm(id) != 0 && m_selected_icon == 0)) {
        m_icons[1].m_on = 0;
        m_icons[0].select();
        change_steps_after_delay(&s_entry_rematch_sync_steps, ENTRY_MENU_DELAY_FRAMES);
        sound_play_bank2_2_d(NCS_SE_BTL_RESULT_CONTINUE);
        return;
    }
    if (m_icons[1].touch_area_update(id) == 0) {
        if (check_menu_confirm(id) == 0)
            return;
        if (m_selected_icon != 1)
            return;
    }
    m_icons[0].m_on = 0;
    m_icons[1].select();
    change_steps_after_delay(&s_entry_quit_confirm_steps, ENTRY_MENU_DELAY_FRAMES);
    sound_play_bank2_2_d(NCS_SE_BTL_RTN);
}

void dScEntry_c::enter_rematch_prompt()
{
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    s_entry_graph_callback.set_bg2_screen_base(1);
    s_entry_graph_callback.queue_bg2_screen(load_file(FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN));
    load_compressed_file_at(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN, G2S_GetBG3ScrPtr());
    DialogMessage::display_vs_exit_text(0x1f);

    g_main_screen_layers |= DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    m_selected_icon = 0;
    m_icons[0].place_at(ENTRY_ICON_WIDE_BUTTON, 0, ENTRY_SCREEN_CENTER_X, ENTRY_DISCONNECT_RETRY_Y);
    m_icons[1].place_at(ENTRY_ICON_WIDE_BUTTON, 0, ENTRY_SCREEN_CENTER_X, ENTRY_DISCONNECT_QUIT_Y);
    m_icon_count = ENTRY_ICON_COUNT_PAIR;
    G2_SetBlendAlpha(
            DISPLAY_LAYER_BG2, DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ, ENTRY_ALPHA_EV1, ENTRY_ALPHA_EV2
    );
    m_disconnect_hide_mask = ENTRY_REMOTE_PLAYERS_MASK;
    if (g_session_state != SESSION_NONE)
        g_session_state = SESSION_SYNC_HOST_MASK;
    clear_local_player_ready_for_rematch();
    m_step_work[0] = 0;
    m_step_work[1] = 0;
    sound_play_bank2_2_d(NCS_SE_BTL_RESULT_MENU_LAUNCH);
    Audio::load_and_set_music_layer1(NCS_BGM_VSSHIRO);
}

void dScEntry_c::render_results()
{
    int id = get_local_player_id();
    g_oam::render(
            false,
            s_results_title_sprite,
            ENTRY_SCREEN_CENTER_X,
            ENTRY_TITLE_Y,
            -1,
            -1,
            FX32_ONE,
            FX32_ONE,
            0,
            -1
    );
    render_player_scores();

    u8* p = g_vs_round_winners + id;
    OamEntry* sb;
    if (*p != 0)
        sb = s_win_text_sprites_by_language[get_language_index()];
    else
        sb = s_lose_text_sprites_by_language[get_language_index()];

    {
        int i = 0;
        do {
            int fix = (i == m_step_work[1]) ? FX32_CONST(0.875) : FX32_ONE;
            g_oam::render(true, sb, ENTRY_SCREEN_CENTER_X, ENTRY_RESULT_TEXT_Y, -1, -1, fix, 0);
            if (sb->attr3 == OAM_ATTR3_LAST)
                break;
            sb++;
            i++;
        } while (1);

        m_step_work[0]++;
        if (m_step_work[0] >= ENTRY_BLINK_FRAMES) {
            m_step_work[0] = 0;
            m_step_work[1]++;
            if (m_step_work[1] > i)
                m_step_work[1] = 0;
        }
    }

    if (*p != 0) {
        oam_animation_draw(&m_oam_animations[2], ENTRY_SCREEN_CENTER_X, ENTRY_RESULT_FIGURE_Y);
        oam_animation_draw(&m_oam_animations[0], ENTRY_SCREEN_CENTER_X, ENTRY_RESULT_FIGURE_Y);
    } else {
        oam_animation_draw(&m_oam_animations[0], ENTRY_SCREEN_CENTER_X, ENTRY_RESULT_FIGURE_Y);
        oam_animation_draw(&m_oam_animations[3], ENTRY_LOSER_FIGURE_LEFT_X, ENTRY_LOSER_FIGURE_Y);
        oam_animation_draw(&m_oam_animations[2], ENTRY_LOSER_FIGURE_RIGHT_X, ENTRY_LOSER_FIGURE_Y);
    }
    oam_animation_draw(&m_oam_animations[1], ENTRY_SCREEN_CENTER_X, ENTRY_RESULT_FIGURE_Y);
}

void dScEntry_c::update_results()
{
    int id;
    int acc;
    int i;
    u8* p;

    id = get_local_player_id();
    if (is_go_signal_raised() != 0) {
        clear_local_player_ready();
        clear_go_signal();
        change_steps_after_delay(&s_entry_rematch_prompt_steps, ENTRY_SYNC_DELAY_FRAMES);
        sound_play_bank2_2_d(NCS_SE_BTL_RESULT_MENU_LAUNCH_USER);
    } else {
        if (link_is_host() != 0) {
            if (m_step_work[3] == 0) {
                acc = 0;
                for (i = 0; i < ENTRY_MAX_PLAYERS; i++) {
                    if (g_session_slot_present[i] != 0) {
                        acc |= g_pad_data[i].pressed & (PAD_BUTTON_SELECT | PAD_BUTTON_START);
                        acc |= g_touch_info[i].held && g_touch_info[i].edge;
                    }
                }
                m_step_delay -= g_frame_step;
                if (m_step_delay <= 0 || (m_step_delay < ENTRY_RESULTS_SKIP_DELAY && acc != 0)) {
                    set_local_player_ready();
                    m_step_work[3] = 1;
                }
            } else {
                if (are_players_ready() != 0)
                    raise_go_signal();
            }
        } else if (m_step_work[3] == 0) {
            m_step_delay -= g_frame_step;
            if (m_step_delay < ENTRY_RESULTS_READY_DELAY) {
                set_local_player_ready();
                m_step_work[3] = 1;
            }
        }
        if ((g_pad_data[get_local_player_id()].pressed & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) != 0)
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    }

    oam_animation_update(&m_oam_animations[0]);
    oam_animation_update(&m_oam_animations[1]);
    oam_animation_update(&m_oam_animations[2]);
    p = g_vs_round_winners + id;
    if (*p == 0)
        oam_animation_update(&m_oam_animations[3]);
    if (m_oam_animations[0].enabled == 0) {
        if (m_oam_animations[1].enabled == 0) {
            m_oam_animations[0].affine = 0;
            m_oam_animations[1].enabled = 1;
            m_oam_animations[1].affine = 1;
            if (*p == 0) {
                m_oam_animations[2].enabled = 1;
                m_oam_animations[2].affine = 1;
                m_oam_animations[3].enabled = 1;
                m_oam_animations[3].affine = 1;
            }
        }
    }
}

void dScEntry_c::enter_results()
{
    int id;

    id = get_local_player_id();
    m_step_delay = ENTRY_RESULTS_FRAMES;
    m_step_work[0] = 0;
    m_step_work[1] = 0;

    if (g_vs_round_winners[id] != 0) {
        load_compressed_file_at(FILE_D_2D_BATTLE_BTM_RESULTS_WINS_NSC_BIN, G2S_GetBG3ScrPtr());
        m_oam_animations[0].init((int*)&s_winner_oam_anim0, 1, 1, 1, 1);
        m_oam_animations[1].init((int*)&s_winner_oam_anim1, 1, 0, 0, 0);
        m_oam_animations[2].init((int*)&s_winner_oam_anim2, 1, 1, 1, 1);
    } else {
        load_compressed_file_at(FILE_D_2D_BATTLE_BTM_RESULTS_LOSES_NSC_BIN, G2S_GetBG3ScrPtr());
        m_oam_animations[0].init(&s_loser_oam_anim0, 1, 1, 1, 1);
        m_oam_animations[1].init(&s_loser_oam_anim1, 1, 0, 0, 0);
        m_oam_animations[2].init(&s_loser_oam_anim2, 1, 0, 0, 0);
        m_oam_animations[3].init(&s_loser_oam_anim3, 1, 0, 0, 0);
    }

    m_oam_animations[0].palette = id + ENTRY_RESULT_FIGURE_PLTT_BASE;
    m_oam_animations[1].palette = id + ENTRY_RESULT_FIGURE_PLTT_BASE;

    {
        void* bg0 = G2S_GetBG0ScrPtr();
        volatile int zero = 0;
        MI_CpuFill32(bg0, zero, ENTRY_SCREEN_MAP_BYTES);
    }

    DialogMessage::clear_text_layer_vs(0);

    DialogMessage::display_player_name_vs(0x40, 0x20, get_local_player_id() << 24 >> 24);

    g_sub_screen_layers |= DISPLAY_LAYER_BG0;

    clear_local_player_ready();

    m_step_work[3] = 0;
}

void dScEntry_c::arm_link_handshake()
{
    session_arm_handshake();
}

void dScEntry_c::update_match_loading()
{
    if (m_saw_load_signal == 0) {
        if (link_is_load_signal_raised() != 0)
            m_saw_load_signal = 1;
    }
    if (m_step_phase == MATCH_LOAD_RESOURCES) {
        if (g_session_state != SESSION_NONE) {
            if (entry_course_load_started == 0) {
                async_job_start(
                        &dScEntry_c::load_course_resources,
                        g_vs_course_index,
                        ASYNC_JOB_SCENE_PRIORITY,
                        0,
                        ASYNC_JOB_SCENE_STACK_SIZE
                );
                entry_course_load_started = 1;
            }
            if (entry_course_load_started != 0 && async_job_is_done() != 0) {
                m_step_phase = MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR;
                entry_course_load_started = 0;
                link_drop_load_request();
            }
        } else {
            m_step_phase = MATCH_LOAD_READY;
        }
    }
    if (m_step_phase == MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR && m_saw_load_signal != 0) {
        if (link_is_load_signal_raised() == 0)
            m_step_phase = MATCH_LOAD_READY;
    }
    if (m_step_delay > 0) {
        m_step_delay -= g_frame_step;
    }
    if (m_step_phase < MATCH_LOAD_READY)
        return;
    if (m_step_delay > 0)
        return;
    start_match();
    m_behavior_step = 0;
}

void dScEntry_c::load_course_resources(int course)
{
    mHeap::Heap_t* previous_heap = g_game_heap->set_default();
    load_archive(ARCHIVE_AR1);
    int selected_archive = course + ARCHIVE_VS1;
    unsigned int archive;
    for (archive = ARCHIVE_VS1; archive <= ARCHIVE_VS4; ++archive) {
        if (archive == selected_archive)
            continue;
        unload_archive(archive);
    }
    load_archive(selected_archive);
    previous_heap->set_default();
    g_game_mode = GAME_MODE_VS;
    preload_level_overlays(s_vs_course_sublevels[course]);
}

void dScEntry_c::enter_match_loading()
{
    m_ent_obj->send_players_to_exits();
    m_step_delay = ENTRY_MATCH_LOAD_MAX_FRAMES;
    m_step_phase = MATCH_LOAD_RESOURCES;
    m_saw_load_signal = 0;
    if (g_session_state != SESSION_NONE)
        g_match_player_count = ENTRY_MAX_PLAYERS;
    link_raise_load_request();
}

void dScEntry_c::render_course_select_title()
{
    g_oam::render(
            0,
            s_course_select_title_sprite,
            ENTRY_SCREEN_CENTER_X,
            ENTRY_TITLE_Y,
            -1,
            -1,
            FX32_ONE,
            FX32_ONE,
            0,
            -1
    );
}

void dScEntry_c::update_course_select()
{
    if (link_is_not_host() && get_parent_course_index() != g_vs_course_index) {
        g_vs_course_index = get_parent_course_index();
    }
    if (is_go_signal_raised()) {
        u8 action;
        clear_local_player_ready();
        clear_go_signal();
        action = get_course_select_action();
        if (action == 0) {
            int index;
            m_icons[g_vs_course_index].press();
            m_icons[g_vs_course_index].m_ready = 0;
            index = 0;
            for (; index < ENTRY_NUM_VS_COURSES; index++) {
                if (index != g_vs_course_index)
                    m_icons[index].m_on = 0;
            }
            set_steps(&entry_match_loading_steps);
            sound_play_bank2_2_d(NCS_SE_SYS_BATTLE_DECIDE);
            sound_play_bank2_2_d(NCS_SE_BTL_YOSHI_GO);
            return;
        }
        if (action == 1) {
            set_steps(&s_entry_control_settings_steps);
            sound_play_bank2_2_d(NCS_SE_SYS_BATTLE_KEY);
            return;
        }
        set_steps(&s_entry_sound_settings_steps);
        sound_play_bank2_2_d(NCS_SE_SYS_BATTLE_OPTION);
        return;
    }
    if (link_is_host()) {
        if (are_players_ready()) {
            bool touched;
            int index;
            touched = false;
            index = 0;
            icon_c* icon = m_icons;
            for (; index < ENTRY_NUM_VS_COURSES; index++) {
                if (icon->touch_area_update(0)) {
                    touched = true;
                    g_vs_course_index = index;
                    break;
                }
                ++icon;
            }
            if (touched) {
                set_course_select_action(0);
                raise_go_signal();
            } else {
                if (g_pad_data[g_active_player_slot].pressed & PAD_BUTTON_SELECT) {
                    set_course_select_action(1);
                    raise_go_signal();
                } else if (g_pad_data[g_active_player_slot].pressed & PAD_BUTTON_START) {
                    set_course_select_action(2);
                    raise_go_signal();
                }
            }
            set_parent_course_index(g_vs_course_index);
        }
    }
    G2_BlendNone();
    if (g_pad_data[get_local_player_id()].pressed & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    }
}

void dScEntry_c::enter_course_select()
{
    int index;
    int x;
    icon_c* icon;

    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    s_entry_graph_callback.set_bg2_screen_base(1);
    s_entry_graph_callback.queue_bg2_screen(load_file(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN));
    load_compressed_file_at(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN, G2S_GetBG3ScrPtr());

    if (link_is_host() != 0)
        DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(16), ENTRY_MSG_FIELD_WIDTH, 0x21, -1);
    else
        DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(17), ENTRY_MSG_FIELD_WIDTH, 0x1d, -1);

    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;

    icon = m_icons;
    index = 0;
    x = ENTRY_COURSE_ICON_X;
    for (; index < ENTRY_NUM_VS_COURSES; index++) {
        icon->place_at(ENTRY_ICON_COURSE_CHOICE, index, x, ENTRY_COURSE_ICON_Y);
        m_icons[index].m_on = 1;
        m_icons[index].m_press_time = ENTRY_COURSE_PRESS_FRAMES;
        x += ENTRY_COURSE_ICON_PITCH;
        ++icon;
    }

    g_vs_course_index = ENTRY_NUM_VS_COURSES;
    m_icons[ENTRY_NUM_VS_COURSES].place_at(
            ENTRY_ICON_COURSE_MARKER,
            ENTRY_NUM_VS_COURSES,
            ENTRY_SCREEN_CENTER_X,
            -ENTRY_COURSE_MARKER_START_Y
    );
    m_icon_count = ENTRY_NUM_VS_COURSES + 1;
    set_local_player_ready();
    clear_go_signal();
}

void dScEntry_c::update_player_select_intro()
{
    if (link_is_not_host()) {
        if (!m_player_select_ready) {
            m_ent_obj->walk_players_to_slots();
            if (m_ent_obj->play_select_anim_when_idle(get_local_player_id()))
                m_player_select_ready = 1;
        }
        if (m_player_select_ready)
            m_step_phase = 1;
    }

    if (is_go_signal_raised()) {
        clear_local_player_ready();
        clear_go_signal();
        change_steps_after_delay(&entry_course_select_steps, ENTRY_SYNC_DELAY_FRAMES);
        return;
    }

    if (m_step_delay > 0) {
        m_step_delay -= g_frame_step;
        return;
    }
    if (!m_step_phase)
        return;
    set_local_player_ready();
    if (!link_is_host())
        return;
    if (!are_players_ready())
        return;
    raise_go_signal();
}

void dScEntry_c::enter_player_select_intro()
{
    int row;
    int col;
    u16* tiles;
    u32 palette;
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    if (get_language_index() == 0)
        load_compressed_file_at(FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_NSC_BIN, G2S_GetBG2ScrPtr());
    else
        load_compressed_file_at(FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_FGIS_NSC_BIN, G2S_GetBG2ScrPtr());
    load_compressed_file_at(FILE_D_2D_BATTLE_PLAYER_SELECT_BG2_NSC_BIN, G2S_GetBG3ScrPtr());

    tiles = static_cast<u16*>(G2S_GetBG2ScrPtr()) + ENTRY_PANEL_TILE_ROW * ENTRY_SCR_WIDTH_TILES
            + ENTRY_PANEL_TILE_COL;
    palette = (static_cast<u32>(get_local_player_id() + ENTRY_PANEL_PLTT_BASE) << 28) >> 16;
    for (row = 0; row < ENTRY_PANEL_TILES_HIGH; ++row) {
        for (col = 0; col < ENTRY_PANEL_TILES_WIDE; ++col)
            tiles[col] = palette | (tiles[col] & ENTRY_SCR_NO_PALETTE);
        tiles += ENTRY_SCR_WIDTH_TILES;
    }
    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    m_icon_count = 0;
    m_step_delay = ENTRY_PLAYER_SELECT_INTRO_FRAMES;
    if (link_is_not_host()) {
        m_step_phase = 0;
        m_player_select_ready = 0;
        m_waiting.sync_ticks = 0;
    } else {
        m_step_phase = 1;
    }
    sound_play_bank2_2_d(NCS_SE_BTL_YOU_ARE);
}

void dScEntry_c::update_player_sync()
{
    m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_DOWNLOADING, 0);

    switch (m_step_phase) {
        case 0: {
            u8 active_players = g_session_player_count;
            int session_players = link_get_posted_player_count();
            if (active_players == session_players) {
                session_arm_handshake();
                ++m_step_phase;
            } else {
                ++m_waiting.player_wait_ticks;
                if (m_waiting.player_wait_ticks >= ENTRY_PLAYER_WAIT_TIMEOUT)
                    g_session_abort_requested = 1;
            }
            break;
        }
        case PLAYER_WAIT_FIRST_HANDSHAKE:
            if (session_is_handshake_done())
                ++m_step_phase;
            break;
        case PLAYER_WAIT_HOST_SIGNAL: {
            int host_ready = link_is_load_signal_raised();
            if (host_ready) {
                session_arm_handshake();
                ++m_step_phase;
            }
            break;
        }
        case PLAYER_WAIT_SECOND_HANDSHAKE:
            if (session_is_handshake_done()) {
                change_steps_with_fade(&entry_player_select_intro_steps);
                u8 observed_players = g_linked_player_count;
                int session_players = link_get_posted_player_count();
                if (observed_players == session_players) {
                    sound_play_bank2_2_d(NCS_SE_BTL_FINISH_DOWNLOAD);
                    return;
                }
            }
            break;
    }

    if (m_step_phase < 1)
        return;
    ++m_waiting.sync_ticks;
    if (m_waiting.sync_ticks >= ENTRY_SYNC_TIMEOUT)
        g_session_abort_requested = 1;
}

void dScEntry_c::enter_player_sync()
{
    if (link_is_not_host()) {
        g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
        void* screen = load_file(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN);
        s_entry_graph_callback.queue_bg2_screen(screen);
        DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(17), ENTRY_MSG_FIELD_WIDTH, 0x1d, -1);
        g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
        m_icon_count = 0;
        m_waiting.wavePhase = 0;
        m_waiting.wave_delay = ENTRY_WAVE_PAUSE_FRAMES;
    }
    m_step_phase = 0;
    m_waiting.player_wait_ticks = 0;
    m_waiting.sync_ticks = 0;
}

void dScEntry_c::render_waiting_text()
{
    OamEntry* glyph = g_language_obj_sprites[get_language_index()];

    if (m_waiting.wave_delay <= 0) {
        int phase;
        bool waving;

        phase = m_waiting.wavePhase;
        waving = false;
        do {
            int y;
            if (phase >= 0 && phase < DEG(360)) {
                waving = true;
                y = (FX_SinCosTable_[2 * ((u16)(s16)(u16)phase >> 4)] >> ENTRY_WAVE_SHIFT)
                        + ENTRY_WAVE_CENTER_Y;
            } else {
                y = ENTRY_WAVE_CENTER_Y;
            }
            g_oam::render(true, glyph, ENTRY_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);
            if (glyph->attr3 == OAM_ATTR3_LAST)
                break;
            ++glyph;
            phase -= DEG(45);
        } while (true);

        m_waiting.wavePhase += DEG(11.25);
        if (!waving)
            m_waiting.wave_delay = ENTRY_WAVE_PAUSE_FRAMES;
    } else {
        g_oam::render_sub(glyph, ENTRY_SCREEN_CENTER_X, ENTRY_WAVE_CENTER_Y);
        m_waiting.wave_delay -= g_frame_step;
        m_waiting.wavePhase = 0;
    }
}

void dScEntry_c::update_session_start()
{
    m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_DOWNLOADING, 0);
    if (m_step_phase == 0) {
        m_ent_obj->walk_players_to_slots();
        m_step_phase = m_ent_obj->play_select_anim_when_idle(get_local_player_id());
    }
    if (link_get_mode() != LINK_MODE_LOCAL)
        return;
    load_text_narcs();
    load_archive(ARCHIVE_AR0);
    load_archive(ARCHIVE_EN1);
    session_start(SESSION_SEAT_POSTED_PLAYERS);
    set_steps(&s_entry_player_sync_steps);
}

void dScEntry_c::enter_session_start()
{
    m_ent_obj->walk_players_to_slots();
    g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    s_entry_graph_callback.queue_bg2_screen(g_session_waiting_screen);
    g_session_waiting_screen = 0;
    DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(17), ENTRY_MSG_FIELD_WIDTH, 0x1d, -1);
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    m_icon_count = 0;
    m_waiting.wavePhase = 0;
    m_waiting.wave_delay = ENTRY_WAVE_PAUSE_FRAMES;
    sound_play_bank2_2_d(NCS_SE_BTL_START_DOWNLOAD);
    m_step_phase = m_ent_obj->play_select_anim_when_idle(get_local_player_id());
}

void dScEntry_c::update_solo_start()
{
    int link_mode = link_get_mode();
    if (link_mode != 0)
        return;
    deallocate(g_session_waiting_screen);
    g_session_waiting_screen = 0;
    load_text_narcs();
    load_archive(ARCHIVE_AR0);
    load_archive(ARCHIVE_EN1);
    set_steps(&entry_course_select_steps);
}

void dScEntry_c::enter_solo_start()
{
    m_icon_count = 0;
}

void dScEntry_c::update_solo_confirm()
{
    if (m_step_phase == 0)
        m_step_phase = m_ent_obj->play_select_anim_when_idle(get_local_player_id()) != 0;
    if (m_step_phase == 0)
        return;
    if (m_icons[0].touch_area_update(-1) != 0 || (check_menu_confirm(-1) != 0 && m_selected_icon == 0)) {
        m_icons[1].m_on = 0;
        m_icons[0].select();
        set_num_players(1);
        change_steps_after_delay(&s_entry_solo_start_steps, ENTRY_MENU_DELAY_FRAMES);
        sound_play_bank2_2_d(NCS_SE_BTL_BTN);
        return;
    }
    if (m_icons[1].touch_area_update(-1) == 0) {
        if (check_menu_confirm(-1) == 0)
            return;
        if (m_selected_icon != 1)
            return;
    }
    m_icons[0].m_on = 0;
    m_icons[1].select();
    change_steps_after_delay(&s_entry_quit_confirm_steps, ENTRY_MENU_DELAY_FRAMES);
    m_ent_obj->stop_select_anim();
    sound_play_bank2_2_d(NCS_SE_BTL_RTN);
}

void dScEntry_c::enter_solo_confirm()
{
    g_sub_screen_layers = g_sub_screen_layers & ~DISPLAY_LAYER_BG0;
    s_entry_graph_callback.set_bg2_screen_base(2);
    DialogMessage::display_dont_save_text_vs(0x11);

    g_sub_screen_layers = g_sub_screen_layers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    m_selected_icon = 1;
    m_icons[0].place_at(ENTRY_ICON_HALF_BUTTON, 0, ENTRY_HALF_BUTTON_LEFT_X, ENTRY_OK_ROW_Y);
    m_icons[1].place_at(ENTRY_ICON_HALF_BUTTON, 0, ENTRY_HALF_BUTTON_RIGHT_X, ENTRY_OK_ROW_Y);

    m_icon_count = ENTRY_ICON_COUNT_PAIR;
    session_stop();
    {
        int local_player = get_local_player_id();
        m_step_phase = m_ent_obj->play_select_anim_when_idle(local_player) != 0;
    }
}

void dScEntry_c::render_recruit_text()
{
    OamEntry* attr;

    attr = s_recruit_text_sprites_by_language[get_language_index()];

    if (m_waiting.wave_delay <= 0) {
        int ang;
        bool flag;

        ang = m_waiting.wavePhase;
        flag = false;

        do {
            int y;

            if (ang >= 0 && ang < DEG(360)) {
                flag = true;
                y = (FX_SinCosTable_[2 * ((u16)(s16)(u16)ang >> 4)] >> ENTRY_WAVE_SHIFT)
                        + ENTRY_WAVE_SUB_CENTER_Y;
            } else {
                y = ENTRY_WAVE_SUB_CENTER_Y;
            }

            g_oam::render(true, attr, ENTRY_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);

            if (attr->attr3 == OAM_ATTR3_LAST)
                break;

            attr += 1;
            ang -= DEG(45);
        } while (1);

        m_waiting.wavePhase += DEG(11.25);

        if (!flag)
            m_waiting.wave_delay = ENTRY_WAVE_PAUSE_FRAMES;
    } else {
        g_oam::render_sub(attr, ENTRY_SCREEN_CENTER_X, ENTRY_WAVE_SUB_CENTER_Y);
        m_waiting.wave_delay -= g_frame_step;
        m_waiting.wavePhase = 0;
    }
}

void dScEntry_c::update_recruit()
{
    int local_player = get_local_player_id();
    int player_count = g_session_player_count;
    for (int i = 1; i < ENTRY_MAX_PLAYERS; i++) {
        DialogMessage::draw_player_name_vs((unsigned char)i, (signed char)i, 0);
    }
    m_ent_obj->walk_players_to_slots();
    m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_CONNECTING, 0);
    if (g_session_slot_present[local_player] == 0)
        return;
    if (player_count < ENTRY_MAX_PLAYERS) {
        if (m_icons[0].touch_area_update(0) == 0) {
            if (check_menu_confirm(0) == 0)
                return;
        }
    }
    m_icons[0].press();
    if (player_count <= 1) {
        change_steps_after_delay(&s_entry_solo_confirm_steps, ENTRY_MENU_DELAY_FRAMES);
    } else {
        link_release_download_play_wait_veneer();
        change_steps_after_delay(&s_entry_session_start_steps, ENTRY_MENU_DELAY_FRAMES);
    }
    sound_play_bank2_2_d(NCS_SE_BTL_TOP_START_BUT);
}

void dScEntry_c::enter_recruit()
{
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
    s_entry_graph_callback.set_bg2_screen_base(1);
    DialogMessage::display_recruit_text_vs();
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    m_icons[0].place_at(ENTRY_ICON_WIDE_BUTTON, 0, ENTRY_SCREEN_CENTER_X, ENTRY_OK_ROW_Y);
    m_icon_count = 1;
    m_step_phase = 0;
    m_waiting.wavePhase = 0;
    m_waiting.wave_delay = ENTRY_WAVE_PAUSE_FRAMES;
}

void dScEntry_c::update_step_fade_out()
{
    ++m_fade_tick;
    if (m_fade_tick & 1)
        return;
    ++m_fade_brightness;
    G2S_ChangeBlendBrightness(m_fade_brightness);
    if (m_fade_brightness < ENTRY_FADE_MAX_BRIGHTNESS)
        return;
    m_is_fading = 1;
    set_steps(m_pending_steps);
}

void dScEntry_c::enter_step_fade_out()
{
    G2_BlendNone();
    G2S_SetBlendBrightness(ENTRY_BLEND_SUB_LAYERS, 0);
    m_fade_brightness = 0;
    m_fade_tick = 0;
}

void dScEntry_c::update_step_delay()
{
    m_step_delay -= g_frame_step;
    if (m_step_delay > 0)
        return;
    set_steps(m_pending_steps);
}

static inline int has_connection_error()
{
    return g_session_state == SESSION_CONNECTION_ERROR;
}

void dScEntry_c::handle_player_disconnect(const VsStepSet* resume_steps)
{
    u8 active_peer_mask;
    u8* peer_active;
    int player;
    u8 disconnect_flags;

    g_sub_screen_layers = g_sub_screen_layers & ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
    active_peer_mask = 0;
    peer_active = &g_session_slot_present[1];
    for (player = 1; player < ENTRY_MAX_PLAYERS; player++) {
        if (peer_active[0])
            active_peer_mask = active_peer_mask | (1 << player);
        peer_active++;
    }
    disconnect_flags = g_session_disconnect_bits;
    if (has_connection_error()) {
        s_entry_graph_callback.set_bg2_screen_base(ENTRY_BG2_BASE_ERROR);
        session_leave();
        {
            if ((disconnect_flags & SESSION_DISCONNECT_LOST_MASK) != 0
                || m_behavior_step == s_entry_player_sync_behavior_step) {
                if (get_owner_language() == OS_LANGUAGE_GERMAN)
                    DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(5), ENTRY_MSG_FIELD_WIDTH, 0x15, -1);
                else
                    DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(6), ENTRY_MSG_FIELD_WIDTH, 0x15, -1);
            } else {
                DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(6), ENTRY_MSG_FIELD_WIDTH, 0x13, -1);
            }
        }
        m_behavior_step = 0;
        g_main_screen_layers = g_main_screen_layers & ~m_disconnect_hide_mask;
        if (m_disconnect_hide_mask)
            m_render_step = 0;
        G2_SetBlendBrightness(ENTRY_BLEND_ALL_LAYERS, -ENTRY_ERROR_DIM);
        G2S_BlendNone();
        Audio::stop_loaded_music_layer1(ENTRY_ERROR_MUSIC_FADE_FRAMES);
        sound_play_bank2_2_d(NCS_SE_BTL_CONNECT_ERROR);
        m_ent_obj->m_suspended = 1;
    } else {
        s_entry_graph_callback.set_bg2_screen_base(ENTRY_BG2_BASE_WAITING);
        if ((link_is_not_host() && g_session_slot_present[0] == 0)
            || (link_is_host() && active_peer_mask == 0)) {
            if (link_is_not_host())
                DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(9), ENTRY_MSG_FIELD_WIDTH, 0x1b, 0);
            else
                DialogMessage::display_message_vs(ENTRY_MSG_MAP_POS(9), ENTRY_MSG_FIELD_WIDTH, 0x1a, -1);
            session_leave();
            change_steps_after_delay(&s_entry_quit_message_steps, ENTRY_QUIT_MESSAGE_FRAMES);
            g_main_screen_layers = g_main_screen_layers & ~m_disconnect_hide_mask;
            if (m_disconnect_hide_mask)
                m_render_step = 0;
            G2_SetBlendBrightness(ENTRY_BLEND_ALL_LAYERS, -ENTRY_ERROR_DIM);
            sound_play_bank2_2_d(NCS_SE_BTL_ENTRY_REMOVED);
        } else {
            for (player = 0; player < ENTRY_MAX_PLAYERS; player++) {
                int bit = 1 << player;
                if (disconnect_flags & bit) {
                    DialogMessage::display_message_vs(
                            ENTRY_MSG_MAP_POS(9), ENTRY_MSG_FIELD_WIDTH, 0x1c, (s8)(u8)player
                    );
                    g_session_disconnect_bits = g_session_disconnect_bits & ~bit;
                    change_steps_after_delay(resume_steps, ENTRY_RESUME_MESSAGE_FRAMES);
                    sound_play_bank2_2_d(NCS_SE_BTL_ENTRY_REMOVED);
                    break;
                }
            }
        }
    }
    g_sub_screen_layers = g_sub_screen_layers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    m_icon_count = 0;
}

void dScEntry_c::change_steps_with_fade(const VsStepSet* steps)
{
    m_pending_steps = steps;
    StepProc m_render_slot = m_render_step;
    set_steps(&entry_fade_out_steps);
    m_render_step = m_render_slot;
}

void dScEntry_c::change_steps_after_delay(const VsStepSet* steps, s32 delay)
{
    m_pending_steps = steps;
    m_step_delay = delay;
    StepProc m_render_slot = m_render_step;
    set_steps(&entry_delay_steps);
    m_render_step = m_render_slot;
}

void dScEntry_c::set_steps(const VsStepSet* steps)
{
    m_enter_step = steps->enter;
    m_behavior_step = steps->m_behavior_slot;
    m_render_step = steps->m_render_slot;
    if (m_enter_step != 0)
        (this->*m_enter_step)();
}

s32 dScEntry_c::cleanup_resources()
{
    session_arm_handshake();
    if (g_session_waiting_screen != 0) {
        deallocate(g_session_waiting_screen);
        g_session_waiting_screen = 0;
    }
    g_graph_callback = 0;
    Audio::unset_player_voice_group();
    clean_common_model_data_arr();
    return 1;
}

void dScEntry_c::on_pending_destroy()
{ }

s32 dScEntry_c::render()
{
    if (m_render_step != 0)
        (this->*m_render_step)();
    session_draw_link_icon();
    return 1;
}

s32 dScEntry_c::behavior()
{
    if (m_is_fading != 0) {
        m_fade_tick++;
        if ((m_fade_tick & 1) == 0) {
            m_fade_brightness--;
            G2S_ChangeBlendBrightness(m_fade_brightness);
            if (m_fade_brightness == 0) {
                G2S_BlendNone();
                m_fade_brightness = 0;
                m_is_fading = 0;
            }
        }
    }

    if (g_scene_fader->is_at_start() == 0 || m_is_fading != 0)
        return 1;

    if (g_session_state != SESSION_NONE) {
        if (has_connection_error())
            handle_player_disconnect(&s_entry_quit_message_steps);
    }

    if (m_behavior_step != 0)
        (this->*m_behavior_step)();

    {
        int i = 0;
        int num_items = m_icon_count;
        if (num_items > 0) {
            icon_c* o = m_icons;
            do {
                o->behavior();
                i++;
                o++;
            } while (i < m_icon_count);
        }
    }
    return 1;
}

s32 dScEntry_c::init_resources()
{
    enable3_d_engines();
    multiplayer_screens_set_up_display();

    {
        if (is_result_scene(this) || create_param != ENTRY_START_NEW || link_is_host() != 0) {
            load_text_narcs();
            load_archive(ARCHIVE_AR0);
            load_archive(ARCHIVE_EN1);
            multiplayer_screens_load_sub_graphics();
        }
    }

    {
        void* palette_data = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN);
        GXS_LoadBGPltt(palette_data, 0, ENTRY_SUB_BG_PLTT_FIRST_SIZE);
        deallocate(palette_data);
    }
    {
        void* palette_data = load_file(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NCL_BIN);
        GXS_LoadBGPltt(palette_data, ENTRY_SUB_BG_PLTT_FIRST_SIZE, ENTRY_SUB_BG_PLTT_SECOND_SIZE);
        deallocate(palette_data);
    }

    G2_SetBG0Priority(ENTRY_BG_PRIORITY_BACK);
    G2_SetBG2Priority(ENTRY_BG_PRIORITY_FRONT);
    G2_SetBG3Priority(1);
    set_bg0_offset(0, 0);
    set_bg2_offset(0, 0);
    set_bg3_offset(0, 0);
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;

    G2S_SetBG0Priority(1);
    G2S_SetBG2Priority(ENTRY_BG_PRIORITY_BACK);
    G2S_SetBG3Priority(ENTRY_BG_PRIORITY_BACK);
    set_sub_bg0_offset(0, 0);
    set_sub_bg2_offset(0, 0);
    set_sub_bg3_offset(0, 0);
    g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;

    m_fade_brightness = 0;
    m_fade_tick = 0;
    m_is_fading = 0;

    if (g_session_waiting_screen != 0) {
        deallocate(g_session_waiting_screen);
        g_session_waiting_screen = 0;
    }
    m_disconnect_hide_mask = 0;
    load_font3_d();

    {
        if (is_entry_scene(this)) {
            init_entry_resources();
            if (create_param == ENTRY_START_NEW) {
                if (link_get_mode() == LINK_MODE_LOCAL) {
                    g_session_waiting_screen = load_file(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN);
                    unload_archive(ARCHIVE_AR0);
                    session_start(SESSION_RANK_PLAYERS);
                }
                {
                    int local_player = get_local_player_id();
                    post_controller_mode(local_player, g_controller_inputs[g_active_player_slot].mode);
                }
            }
        } else {
            init_result_resources();
        }
    }

    s_entry_graph_callback.init(this, 1);
    g_graph_callback = &s_entry_graph_callback;
    Audio::load_initial_group(ENTRY_SOUND_GROUP);

    {
        if (is_entry_scene(this)) {
            if (create_param < ENTRY_START_REMATCH) {
                Audio::load_and_set_music_layer1(NCS_BGM_VSSHIRO);
            }
        } else {
            if (g_vs_round_winners[get_local_player_id()] != 0) {
                Audio::load_and_set_music_layer1(NCS_BGM_VSWIN);
            } else {
                Audio::load_and_set_music_layer1(NCS_BGM_VSLOSE);
            }
        }
    }

    g_frame_step = ENTRY_FRAME_STEP;
    g_session_active = 0;
    return 1;
}

bool dScEntry_c::before_init_resources()
{
    return reset_faders_and_sound();
}

void* d_sc_entry_c_class_init_result(void)
{
    return new dScEntry_c;
}

SpriteAnimation::SpriteAnimation()
{ }

dScEntry_c::icon_c::icon_c()
{ }

extern OamEntry s_recruit_text_sprites_en[];
extern OamEntry s_recruit_text_sprites_fr[];
extern OamEntry s_recruit_text_sprites_de[];
extern OamEntry s_recruit_text_sprites_it[];
extern OamEntry s_recruit_text_sprites_es[];
extern OamEntry* g_controller_mode_texts_es[];
extern OamEntry* g_controller_mode_texts_it[];
extern OamEntry* g_controller_mode_texts_de[];
extern OamEntry* g_controller_mode_texts_fr[];
extern OamEntry s_win_text_sprites_en[];
extern OamEntry s_lose_text_sprites_en[];
extern OamEntry s_lose_text_sprites_it[];
extern OamEntry s_win_text_sprites_it[];
extern OamEntry s_win_text_sprites_fr[];
extern OamEntry s_lose_text_sprites_fr[];
extern OamEntry s_win_text_sprites_de[];
extern OamEntry s_lose_text_sprites_de[];
extern OamEntry s_lose_text_sprites_es[];
extern OamEntry s_win_text_sprites_es[];
extern SpriteAnimFrame s_winner_oam_anim1_frames[];
extern SpriteAnimFrame s_winner_oam_anim0_frames[];
extern SpriteAnimFrame s_winner_oam_anim2_frames[];

OamEntry s_selection_cursor_sprite[1] = {
    { 0x00f8, 0x41f8, 0xf5d2, 0xffff },
};

OamEntry* s_recruit_text_sprites_by_language[5] = { s_recruit_text_sprites_en,
                                                   s_recruit_text_sprites_fr,
                                                   s_recruit_text_sprites_de,
                                                   s_recruit_text_sprites_it,
                                                   s_recruit_text_sprites_es };
int s_results_bottom_char_files[5] = {
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ENG, FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_GER, FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_SPA,
};
int s_results_top_char_files[5] = {
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ENG, FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_GER, FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_SPA,
};
int s_course_player_select_char_files[5] = {
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ENG,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_GER,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_SPA,
};
int s_play_mode_select_screen_files[5] = {
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN,
};
int* s_controller_mode_texts_by_language[5] = { (int*)g_oam::g_controller_mode_texts,
                                                (int*)g_controller_mode_texts_fr,
                                                (int*)g_controller_mode_texts_de,
                                                (int*)g_controller_mode_texts_it,
                                                (int*)g_controller_mode_texts_es };
OamEntry* s_lose_text_sprites_by_language[5] = { s_lose_text_sprites_en,
                                                s_lose_text_sprites_fr,
                                                s_lose_text_sprites_de,
                                                s_lose_text_sprites_it,
                                                s_lose_text_sprites_es };
OamEntry* s_win_text_sprites_by_language[5] = { s_win_text_sprites_en,
                                               s_win_text_sprites_fr,
                                               s_win_text_sprites_de,
                                               s_win_text_sprites_it,
                                               s_win_text_sprites_es };
int s_option_screen_files[5] = {
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_E_NSC_BIN, FILE_D_2D_BATTLE_FRAMEWORK_OPTION_F_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_G_NSC_BIN, FILE_D_2D_BATTLE_FRAMEWORK_OPTION_I_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_S_NSC_BIN,
};

entry_anim s_winner_oam_anim0 = { s_winner_oam_anim0_frames, 5 };
entry_anim s_winner_oam_anim1 = { s_winner_oam_anim1_frames, 3 };
entry_anim s_winner_oam_anim2 = { s_winner_oam_anim2_frames, 5 };

OamEntry s_results_title_sprite[4] = {
    { 0x40f0, 0xc180, 0x2000, 0x0000 },
    { 0x40f0, 0xc1c0, 0x2008, 0x0000 },
    { 0x40f0, 0xc000, 0x2010, 0x0000 },
    { 0x40f0, 0xc040, 0x2018, 0xffff },
};
OamEntry s_course_select_title_sprite[4] = {
    { 0x40f0, 0xc180, 0x0000, 0x0000 },
    { 0x40f0, 0xc1c0, 0x0008, 0x0000 },
    { 0x40f0, 0xc000, 0x0010, 0x0000 },
    { 0x40f0, 0xc040, 0x0018, 0xffff },
};
