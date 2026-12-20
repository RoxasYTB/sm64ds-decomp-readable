enum DScMgAmidaCAssetId {
    ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN = 0x000a,
    ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN = 0x000b,
    ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN = 0x000c,
    ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN = 0x000d,
    ASSET_D_2D_MG_AMIDA_FACE_NCL_BIN = 0x000e,
    ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN = 0x000f,
    ASSET_D_2D_MG_AMIDA_NCG_BIN = 0x0010,
    ASSET_D_2D_MG_AMIDA_NCL_BIN = 0x0011,
    ASSET_D_2D_MG_BG_AMIDA1_NCG_BIN = 0x0015,
    ASSET_D_2D_MG_BG_AMIDA1_NCL_BIN = 0x0016,
    ASSET_D_2D_MG_BG_AMIDA1_NSC_BIN = 0x0017,
    ASSET_D_2D_MG_BG_AMIDA2_1_NSC_BIN = 0x0018,
    ASSET_D_2D_MG_BG_AMIDA2_2_NSC_BIN = 0x0019,
    ASSET_D_2D_MG_BG_AMIDA2_NCG_BIN = 0x001a,
    ASSET_D_2D_MG_BG_AMIDA2_NCL_BIN = 0x001b,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCG_BIN = 0x001c,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCL_BIN = 0x001d,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NSC_BIN = 0x001e,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCG_BIN = 0x001f,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCL_BIN = 0x0020,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NSC_BIN = 0x0021,
    ASSET_D_2D_MG_BG_OPTION_NSC_BIN = 0x005b,
    ASSET_D_2D_MG_OPTION_F_NCG_BIN = 0x00db,
    ASSET_D_2D_MG_OPTION_G_NCG_BIN = 0x00dc,
    ASSET_D_2D_MG_OPTION_I_NCG_BIN = 0x00dd,
    ASSET_D_2D_MG_OPTION_NCG_BIN = 0x00de,
    ASSET_D_2D_MG_OPTION_S_NCG_BIN = 0x00df
};

#include "game/player/player_controls.h"
#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_background_control.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "minigame/ghost_leg_lottery.h"
#include "engine/math/vector_2d.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define AMIDA_SETUP       0
#define AMIDA_PLAYING     1
#define AMIDA_RESULT_WAIT 2
#define AMIDA_FINALE      3
#define AMIDA_ROUND_COUNT 5

#define AMIDA_SCREEN_W 256
#define AMIDA_GRID_H 0x158
#define AMIDA_GRID_Y_OFFSET 0xc0
#define AMIDA_Y_MAX 0x98
#define AMIDA_GRID_BYTES (AMIDA_SCREEN_W * AMIDA_GRID_H)
#define AMIDA_MARK_LANE 2
#define AMIDA_MARK_RUNG_MIN 3u
#define AMIDA_MAX_LINES 255

#define AMIDA_NUM_LANES 4
enum {
    AMIDA_RUNGS_NONE,
    AMIDA_RUNGS_FIVE,
    AMIDA_RUNGS_ELEVEN
};
enum {
    AMIDA_SPEEDUP_NONE,
    AMIDA_SPEEDUP_EVERY_OTHER,
    AMIDA_SPEEDUP_EVERY
};
#define AMIDA_BLEND_EV1 6
#define AMIDA_BLEND_EV2 16
#define AMIDA_PARAM_MASK 0xff
#define AMIDA_PARAM_PRESET_LINES 2
#define AMIDA_SOUND_FADE_FRAMES 5
#define AMIDA_PEN_SE_TRACK 4
#define AMIDA_LANE0_X 0x20
#define AMIDA_LANE1_X 0x60
#define AMIDA_LANE2_X 0xa0
#define AMIDA_LANE3_X 0xe0
#define AMIDA_LANE_PITCH 0x40
#define AMIDA_LANE_HALF 0x20
#define AMIDA_LANE_REACH 0x1f
#define AMIDA_RUNG_INSET 2
#define AMIDA_MIN_STROKE 16
#define AMIDA_BRUSH_WIDE 4
#define AMIDA_BRUSH_NARROW 2
#define AMIDA_NUM_RUNGS 11
#define AMIDA_NUM_PIECES 128
#define AMIDA_RAND_15_MASK 0x7fff

enum {
    AMIDA_GOAL_MARIO,
    AMIDA_GOAL_LUIGI,
    AMIDA_GOAL_WARIO,
    AMIDA_GOAL_YOSHI
};

enum {
    AMIDA_DIR_UP_LEFT,
    AMIDA_DIR_UP,
    AMIDA_DIR_UP_RIGHT,
    AMIDA_DIR_LEFT,
    AMIDA_DIR_RIGHT,
    AMIDA_DIR_DOWN_LEFT,
    AMIDA_DIR_DOWN,
    AMIDA_DIR_DOWN_RIGHT
};

#define AMIDA_HURRY_LEFT 0x60
#define AMIDA_HURRY_RIGHT 0xa0
#define AMIDA_HURRY_TOP 0xa0
#define AMIDA_HURRY_BOTTOM 0xc0
#define AMIDA_HURRY_BUTTON_X 128
#define AMIDA_HURRY_BUTTON_Y 176
#define AMIDA_EDGE_W 16
#define AMIDA_EDGE_TOP 0x40
#define AMIDA_EDGE_BOTTOM 0x80
#define AMIDA_EDGE_BOOST_FRAMES 5
#define AMIDA_SIDE_LEFT_X 8
#define AMIDA_SIDE_RIGHT_X 248
#define AMIDA_SIDE_Y 96

#define AMIDA_WALKER_START_Y 0xd4
#define AMIDA_WALKER_START_Y_V2 0xcc
#define AMIDA_LANE_TOP_Y_V2 0xb4
#define AMIDA_LINE_END_Y_V2 0x78
#define AMIDA_PROGRESS_MAX 500
#define AMIDA_SE_TRACK 6
#define AMIDA_SECOND_FRAMES 60
#define AMIDA_SUCCESS_PAUSE_FRAMES 120
#define AMIDA_FAIL_PAUSE_FRAMES 30
#define AMIDA_RESULT_WAIT_FRAMES 60
#define AMIDA_END_DELAY_FRAMES 180
#define AMIDA_BANNER_FRAMES 60
#define AMIDA_SPEED_STEP 5
#define AMIDA_SPEED_MAX 100
#define AMIDA_SPEED_BASE 0xb
#define AMIDA_SPEED_UP_FIRST_STAGE 0x13
#define AMIDA_STAGES_PER_STEP 10
#define AMIDA_HURRY_SPEED_BASE 0x20
#define AMIDA_ACCUM_MASK 0xf
#define AMIDA_LEVEL_LIMIT 0x7cf
#define AMIDA_LEVEL_MAX 0x270e
#define AMIDA_PIECE_LIFE 16
#define AMIDA_TOP_SCREEN_Y_OFFSET 0x20
#define AMIDA_LEVEL_SHUFFLE 10
#define AMIDA_V2_LAST_PATTERN 7
#define AMIDA_RANDOM_PATTERN_FIRST 4
#define AMIDA_RANDOM_PATTERN_COUNT 5
#define AMIDA_LAST_PATTERN 9
#define AMIDA_INK_COLOR 2
#define AMIDA_ANIM_STEP_FRAMES 6
#define AMIDA_ANIM_FRAMES 14
#define AMIDA_FLASH_FRAMES 12
#define AMIDA_FLASH_HOLD 6
#define AMIDA_FLASH_STEP 4
#define AMIDA_FLASH_HOLD_FAST 5
#define AMIDA_FLASH_STEP_FAST 2
#define AMIDA_LANE_SPRITE_DY 4
#define AMIDA_BOARD_SPRITE_Y 184
#define AMIDA_GOAL_ROW_Y 120
#define AMIDA_TALLY_X 0xe0
#define AMIDA_TALLY_Y 0x14
#define AMIDA_BG_CHAR_BYTES 0x6000
#define AMIDA_BG_CHAR_SAVE 0xc000
#define AMIDA_BG_PALETTE_OFFSET 0x60
#define AMIDA_BG_PALETTE_BYTES 0x1a0
#define AMIDA_OBJ_PALETTE_BYTES 0x100
#define AMIDA_BG_PRIORITY_BACK 3
#define AMIDA_BANNER_X 0x80
#define AMIDA_BANNER_Y 0x60
#define AMIDA_RUNG_Y_OFFSET 0x20
#define AMIDA_EXTRA_RUNG_MID_Y 0x2d
#define AMIDA_EXTRA_RUNG_SIDE_Y 0x5a

extern "C" {
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern void free_gfx_slots_by_id(int arg);
extern u32 load_compressed_file_at(int fileID, void* target);
extern void* load_file(int handle);
extern void set_sub_bg2_offset(int a, int b);
extern int get_game_language(void);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern s32 g_frame_step;

struct AmidaPattern {
    s32 walker_count;
    s32 goal_shuffle;
    s32 speed;
    s32 rung_skip;
    s32 extra_rungs;
    s32 walker_stagger;
    s32 speed_up;
};
typedef char AmidaPatternSizeMustBe0x1c[sizeof(AmidaPattern) == 0x1c ? 1 : -1];
extern const AmidaPattern s_amida_patterns[10] = {
    { 1, 1, 1, 1, 0, 0, 1 }, { 1, 1, 3, 2, 0, 0, 1 }, { 2, 2, 1, 1, 0, 3, 1 }, { 1, 1, 4, 2, 1, 0, 0 },
    { 3, 3, 3, 1, 0, 2, 1 }, { 2, 2, 3, 2, 0, 2, 1 }, { 1, 1, 6, 2, 1, 0, 1 }, { 3, 3, 4, 1, 0, 1, 1 },
    { 2, 1, 1, 1, 0, 3, 1 }, { 3, 2, 4, 2, 0, 4, 0 },
};
extern OamEntry* s_amida_walker_sprite;
extern OamEntry* s_amida_side_sprite;
extern OamEntry* s_amida_hurry_button_sprite;
extern OamEntry* s_amida_board_anim_sprites[];
extern OamEntry* s_amida_lane_anim_sprites[];
extern OamEntry* s_amida_piece_sprites[];
extern OamEntry* s_amida_lane_result_sprites[];
extern OamEntry* s_amida_lane_want_sprites[];
struct AmidaBoardFrames {
    int a[13];
};
extern AmidaBoardFrames s_amida_board_animation_frames;
extern s32 s_amida_lane_targets[];
extern s32 s_amida_lane_saved[];
}
extern void stop_minigame_sounds(int a);
extern int screen_x_to_pan(int a);
extern void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);
extern int
sound_keep_looping_with_track_params(int handle, int a, int sfx, int b, int c, int d, int pan, short e);
extern void amida_restore_bg_chars(void*);
extern void amida_save_bg_chars(void* sb);
extern void* d_sc_mg_amida_c_class_init(void);

namespace Memory {
void* allocate(unsigned int size);
void deallocate(void* ptr);
}

typedef struct {
    int x;
    int y;
} amida_rung_position;
struct AmidaInitialRungs {
    amida_rung_position e[AMIDA_NUM_RUNGS];
};
extern AmidaInitialRungs s_amida_initial_rung_positions;

typedef struct {
    int values[14];
} amida_render_periods;
extern amida_render_periods s_amida_render_periods;

#pragma defer_codegen off

dScMgAmida_c::~dScMgAmida_c()
{ }

int dScMgAmida_c::is_alt_variant()
{
    return (create_param & AMIDA_PARAM_MASK) == 1;
}

int dScMgAmida_c::is_preset_lines()
{
    return ((create_param)&AMIDA_PARAM_MASK) == AMIDA_PARAM_PRESET_LINES;
}

void dScMgAmida_c::init_sub_screen_bg()
{
    int language;
    void* chars;
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG1Mosaic(0);
    G2S_SetBG1Priority(0);
    set_sub_bg1_offset(0, 0);
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
    language = get_game_language();
    chars = G2S_GetBG1CharPtr();
    load_compressed_file_at(s_amida_option_ncg_by_language[language], chars);
    load_compressed_file_at(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
}

void dScMgAmida_c::shuffle_goals(int count)
{
    int i;
    int k;
    int j;
    u32 t;
    int u;

    if (is_preset_lines()) {
        switch (m_pattern_index) {
            case 0:
                m_lane_result[0] = AMIDA_GOAL_MARIO;
                m_lane_result[1] = AMIDA_GOAL_MARIO;
                m_lane_result[2] = AMIDA_GOAL_YOSHI;
                m_lane_result[3] = AMIDA_GOAL_YOSHI;
                break;
            case 1:
            case 3:
            case 5:
                m_lane_result[0] = AMIDA_GOAL_MARIO;
                m_lane_result[1] = AMIDA_GOAL_MARIO;
                m_lane_result[2] = AMIDA_GOAL_LUIGI;
                m_lane_result[3] = AMIDA_GOAL_YOSHI;
                break;
            default:
                for (i = 0; i < AMIDA_NUM_LANES; i++)
                    m_lane_result[i] = i;
                break;
        }
        for (i = 0; i < AMIDA_NUM_LANES; i++)
            m_lane_wants[i] = m_lane_result[i];
        count = 1;
        do {
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                t = random_int_internal(&g_minigame_rng.value);
                u = m_lane_result[i];
                j = (((t >> 16) & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                m_lane_result[i] = m_lane_result[j];
                m_lane_result[j] = u;
            }
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                if (m_lane_wants[k] != m_lane_result[m_lane_perm[k]]) {
                    count = 0;
                    break;
                }
            }
        } while (count == 1);
    } else {
        if (count > AMIDA_NUM_LANES)
            count = AMIDA_NUM_LANES;
        for (k = 0; k < count; k++)
            m_lane_result[k] = 1;
        for (; count < AMIDA_NUM_LANES; count++)
            m_lane_result[count] = 0;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            t = random_int_internal(&g_minigame_rng.value);
            u = m_lane_result[i];
            j = (((t >> 16) & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
            m_lane_result[i] = m_lane_result[j];
            m_lane_result[j] = u;
        }
    }
}

void dScMgAmida_c::clear_stroke()
{
    int row = 0;
    int col;
    int rowoff = 0;

    for (; row < AMIDA_SCREEN_W; row++) {
        for (col = 0; col < AMIDA_GRID_H; col++) {
            unsigned char* base = m_stroke_grid;
            unsigned char* p = (unsigned char*)(rowoff + (int)base) + col;
            if (*p != 0)
                *p = 0;
        }
        rowoff += AMIDA_GRID_H;
    }
    amida_restore_bg_chars(this);
    m_line_start_set = 0;
}

void dScMgAmida_c::paint_square(int brush_x, int brush_y, int colour, int)
{
    u8 line_end_set;
    u8 setup_ink;
    int grid_y;

    if (m_probe_mode == 1) {
        int prev_x;
        int prev_x_minus_one;
        int prev_x_plus_one;
        if ((m_ink_grid + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
            m_probe_hit = 1;
        }
        prev_x = m_prev.x;
        if (brush_x != prev_x || brush_y != m_prev.y) {
            prev_x_minus_one = prev_x - 1;
            if (brush_x == prev_x_minus_one && brush_y == m_prev.y - 1) {
                u8* ink = m_ink_grid;
                if ((ink + (brush_x + 1) * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET]
                    >= AMIDA_MARK_RUNG_MIN) {
                    m_probe_hit = 1;
                } else if ((ink + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET + 1]
                           >= AMIDA_MARK_RUNG_MIN) {
                    m_probe_hit = 1;
                }
            } else {
                prev_x_plus_one = prev_x + 1;
                if (brush_x == prev_x_plus_one && brush_y == m_prev.y - 1) {
                    u8* ink = m_ink_grid;
                    if ((ink + (brush_x - 1) * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET]
                        >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    } else if ((ink + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET + 1]
                               >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    }
                } else if (brush_x == prev_x_minus_one && brush_y == m_prev.y + 1) {
                    u8* ink = m_ink_grid;
                    if ((ink + (brush_x + 1) * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET]
                        >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    } else if ((ink + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET - 1]
                               >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    }
                } else if (brush_x == prev_x_plus_one && brush_y == m_prev.y + 1) {
                    u8* ink = m_ink_grid;
                    if ((ink + (brush_x - 1) * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET]
                        >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    } else if ((ink + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET - 1]
                               >= AMIDA_MARK_RUNG_MIN) {
                        m_probe_hit = 1;
                    }
                }
            }
        }
        m_prev.x = brush_x;
        m_prev.y = brush_y;
        return;
    }

    if (m_line_commit == 1) {
        dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_WIDE);
        if (brush_x < 0)
            return;
        if (brush_x >= AMIDA_SCREEN_W)
            return;
        if (brush_y < -AMIDA_GRID_Y_OFFSET)
            return;
        if (brush_y >= AMIDA_Y_MAX)
            return;
        (m_ink_grid + brush_x * AMIDA_GRID_H)[brush_y + AMIDA_GRID_Y_OFFSET] = m_line_count;
        return;
    }

    line_end_set = m_line_end_set;
    if (line_end_set == 1) {
        dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_NARROW);
        return;
    }

    setup_ink = m_setup_ink;
    grid_y = brush_y + AMIDA_GRID_Y_OFFSET;
    if (setup_ink != 0) {
        dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_WIDE);
        if (brush_x >= 0 && brush_x < AMIDA_SCREEN_W && grid_y >= 0 && grid_y < AMIDA_GRID_H) {
            (m_ink_grid + brush_x * AMIDA_GRID_H)[grid_y] = m_line_count;
        }
    } else {
        u8 mark;
        if (brush_x < 0 || brush_x >= AMIDA_SCREEN_W || grid_y < 0 || grid_y >= AMIDA_GRID_H) {
            dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_WIDE);
            return;
        }
        if (brush_x == AMIDA_LANE0_X || brush_x == AMIDA_LANE1_X || brush_x == AMIDA_LANE2_X
            || brush_x == AMIDA_LANE3_X) {
            if (m_line_start_set == 0) {
                m_line_start_set = 1;
                m_line_start.x = brush_x;
                m_line_start.y = brush_y;
                m_line_end.x = brush_x;
                m_line_end.y = brush_y;
                return;
            }
            if (line_end_set != 0)
                return;
            if (brush_x == m_line_start.x) {
                m_line_end.y = brush_y;
            } else {
                m_line_end_set = 1;
                m_line_end.x = brush_x;
                m_line_end.y = brush_y;
            }
            return;
        }
        if (m_line_start_set == 0) {
            dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_NARROW);
            return;
        }
        mark = (m_stroke_grid + brush_x * AMIDA_GRID_H)[grid_y];
        if ((mark != 0 && m_line_count != mark)
            || ((mark = (m_ink_grid + brush_x * AMIDA_GRID_H)[grid_y]), mark != 0 && m_line_count != mark)) {
            m_line_start_set = 0;
            m_line_end_set = 1;
            return;
        }
    }

    dScMgBase_c::paint_square(brush_x, brush_y, colour, AMIDA_BRUSH_NARROW);
    (m_stroke_grid + brush_x * AMIDA_GRID_H)[grid_y] = m_line_count;
}

void dScMgAmida_c::check_hurry_button()
{
    if (is_preset_lines() == 0)
        return;
    if (m_hurry == 1)
        return;
    unsigned int pressed = 0;
    int player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held != 0) {
        if (g_touch_info[player_slot].edge != 0)
            pressed = 1;
    }
    if (pressed == 0)
        return;
    int touch_x = g_touch_info[player_slot].x;
    int touch_y = g_touch_info[player_slot].y;
    if (touch_x < AMIDA_HURRY_LEFT)
        return;
    if (touch_x >= AMIDA_HURRY_RIGHT)
        return;
    if (touch_y < AMIDA_HURRY_TOP)
        return;
    if (touch_y >= AMIDA_HURRY_BOTTOM)
        return;
    m_hurry = 1;
    Audio::play_bank2_2_d(NCS_SE_MGM_C_CHANGE);
}

void dScMgAmida_c::check_edge_boost()
{
    int player_slot;
    int pressed;
    int touch_x;
    int touch_y;

    if (is_preset_lines())
        return;

    player_slot = g_active_player_slot;
    pressed = 0;
    if (g_touch_info[player_slot].held) {
        if (g_touch_info[player_slot].edge != 0)
            pressed = 1;
    }
    if (pressed != 0) {
        m_pen_locked = 0;
        m_edge_boost_count = 0;
    }
    player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held != 0) {
        touch_x = g_touch_info[player_slot].x;
        touch_y = g_touch_info[player_slot].y;
        if ((touch_x >= 0 && touch_x < AMIDA_EDGE_W && touch_y >= AMIDA_EDGE_TOP
             && touch_y < AMIDA_EDGE_BOTTOM)
            || (touch_x >= AMIDA_SCREEN_W - AMIDA_EDGE_W && touch_x < AMIDA_SCREEN_W
                && touch_y >= AMIDA_EDGE_TOP && touch_y < AMIDA_EDGE_BOTTOM)) {
            if (m_edge_boost_count >= AMIDA_EDGE_BOOST_FRAMES) {
                m_edge_boost = 1;
            } else {
                m_edge_boost_count += 1;
                m_edge_boost = 0;
            }
            m_pen_locked = 1;
        } else {
            m_edge_boost = 0;
            m_pen_locked = 0;
            m_edge_boost_count = 0;
        }
    } else {
        m_edge_boost = 0;
        m_edge_boost_count = 0;
    }
}

static inline int Abs(int v)
{
    return v < 0 ? -v : v;
}

void dScMgAmida_c::handle_pen()
{
    int old_x;
    int old_y;

    if (this->m_line_count >= AMIDA_MAX_LINES)
        return;
    if (this->m_hurry == 1)
        return;

    old_x = this->m_pen.x;
    old_y = this->m_pen.y;

    if (g_touch_info[g_active_player_slot].held != 0) {
        int new_x = g_touch_info[g_active_player_slot].x;
        int new_y = g_touch_info[g_active_player_slot].y;
        if (new_x < 0)
            return;
        if (new_x >= AMIDA_SCREEN_W)
            return;
        if (new_y < 0)
            return;
        if (new_y >= this->m_line_end_y)
            return;
        if (this->m_pen_locked != 0)
            return;
        this->m_pen.x = new_x;
        this->m_pen.y = new_y;
        if (this->m_pen_start.x == -1 || this->m_pen_start.y == -1) {
            this->m_pen_start.x = new_x;
            this->m_pen_start.y = new_y;
            play_bank2_at_screen_x(NCS_SE_MGT_AMIDA_DRAW, this->m_pen_start.x << 12);
        }
        if (old_x == -1 && old_y == -1)
            return;
        if (old_x == this->m_pen.x && old_y == this->m_pen.y) {
            this->m_pen_tapped = 1;
            return;
        }
        mg_draw_line(old_x, old_y, this->m_pen.x, this->m_pen.y, this->m_line_color, 1);
        if (this->m_pen_tapped == 1) {
            this->m_pen_sound_handle = sound_keep_looping_with_track_params(
                    this->m_pen_sound_handle,
                    NCS_SEQARC_SYSTEM,
                    NCS_SE_MGT_AMIDA_DRAW_LV_1,
                    AMIDA_PEN_SE_TRACK,
                    0,
                    0,
                    screen_x_to_pan(this->m_pen.x << 12),
                    0
            );
            return;
        }
        this->m_pen_sound_handle = sound_keep_looping_with_track_params(
                this->m_pen_sound_handle,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGT_AMIDA_DRAW_LV,
                AMIDA_PEN_SE_TRACK,
                0,
                0,
                screen_x_to_pan(this->m_pen.x << 12),
                0
        );
        return;
    } else {
        int released;
        if (g_touch_info[g_active_player_slot].held == 0 && g_touch_info[g_active_player_slot].edge != 0) {
            released = 1;
        } else {
            released = 0;
        }
        if (released != 0) {
            if (this->m_pen_start.x != -1 && this->m_pen_start.y != -1 && old_x != -1 && old_y != -1) {
                if (this->m_line_start_set == 0) {
                    if (Abs(old_x - this->m_pen_start.x) >= AMIDA_MIN_STROKE
                        || Abs(old_y - this->m_pen_start.y) >= AMIDA_MIN_STROKE) {
                        if (old_x >= AMIDA_LANE0_X + 1 && old_x <= AMIDA_LANE0_X + AMIDA_LANE_REACH) {
                            if (this->m_pen_start.x >= AMIDA_LANE1_X - AMIDA_LANE_REACH
                                && this->m_pen_start.x <= AMIDA_LANE1_X - 1) {
                                this->m_line_start.x = AMIDA_LANE1_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE0_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        } else if (old_x >= AMIDA_LANE1_X - AMIDA_LANE_REACH && old_x <= AMIDA_LANE1_X - 1) {
                            if (this->m_pen_start.x >= AMIDA_LANE0_X + 1
                                && this->m_pen_start.x <= AMIDA_LANE0_X + AMIDA_LANE_REACH) {
                                this->m_line_start.x = AMIDA_LANE0_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE1_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        } else if (old_x >= AMIDA_LANE1_X + 1 && old_x <= AMIDA_LANE1_X + AMIDA_LANE_REACH) {
                            if (this->m_pen_start.x >= AMIDA_LANE2_X - AMIDA_LANE_REACH
                                && this->m_pen_start.x <= AMIDA_LANE2_X - 1) {
                                this->m_line_start.x = AMIDA_LANE2_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE1_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        } else if (old_x >= AMIDA_LANE2_X - AMIDA_LANE_REACH && old_x <= AMIDA_LANE2_X - 1) {
                            if (this->m_pen_start.x >= AMIDA_LANE1_X + 1
                                && this->m_pen_start.x <= AMIDA_LANE1_X + AMIDA_LANE_REACH) {
                                this->m_line_start.x = AMIDA_LANE1_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE2_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        } else if (old_x >= AMIDA_LANE2_X + 1 && old_x <= AMIDA_LANE2_X + AMIDA_LANE_REACH) {
                            if (this->m_pen_start.x >= AMIDA_LANE3_X - AMIDA_LANE_REACH
                                && this->m_pen_start.x <= AMIDA_LANE3_X - 1) {
                                this->m_line_start.x = AMIDA_LANE3_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE2_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        } else if (old_x >= AMIDA_LANE3_X - AMIDA_LANE_REACH && old_x <= AMIDA_LANE3_X - 1) {
                            if (this->m_pen_start.x >= AMIDA_LANE2_X + 1
                                && this->m_pen_start.x <= AMIDA_LANE2_X + AMIDA_LANE_REACH) {
                                this->m_line_start.x = AMIDA_LANE2_X;
                                this->m_line_start.y = this->m_pen_start.y;
                                this->m_line_end.x = AMIDA_LANE3_X;
                                this->m_line_end.y = this->m_pen.y;
                            }
                        }
                        if (this->m_line_start.x >= 0 && this->m_line_end.x >= 0) {
                            if (probe_rung(this->m_line_start, this->m_line_end) == 0) {
                                this->m_line_start_set = 1;
                                this->m_line_end_set = 1;
                            }
                        }
                    }
                } else if (this->m_line_end_set == 0) {
                    int dx, dsx, adx, adsx;
                    dx = old_x - this->m_line_start.x;
                    adx = dx < 0 ? -dx : dx;
                    dsx = this->m_pen_start.x - this->m_line_start.x;
                    adsx = dsx < 0 ? -dsx : dsx;
                    if (adx >= adsx) {
                        dx = dx < 0 ? -dx : dx;
                        if (dx >= AMIDA_LANE_HALF) {
                            if (old_x < this->m_line_start.x) {
                                this->m_line_end.x = this->m_line_start.x - AMIDA_LANE_PITCH;
                            } else {
                                this->m_line_end.x = this->m_line_start.x + AMIDA_LANE_PITCH;
                            }
                            this->m_line_start.y = this->m_line_end.y;
                            this->m_line_end.y = this->m_pen.y;
                        }
                    } else {
                        dsx = dsx < 0 ? -dsx : dsx;
                        if (dsx >= AMIDA_LANE_HALF) {
                            if (this->m_pen_start.x < this->m_line_start.x) {
                                this->m_line_end.x = this->m_line_start.x - AMIDA_LANE_PITCH;
                            } else {
                                this->m_line_end.x = this->m_line_start.x + AMIDA_LANE_PITCH;
                            }
                            this->m_line_end.y = this->m_pen_start.y;
                        }
                    }
                    if (this->m_line_start.x >= 0 && this->m_line_end.x >= 0) {
                        if (probe_rung(this->m_line_start, this->m_line_end) == 0) {
                            this->m_line_end_set = 1;
                        }
                    }
                }
            }

            if (this->m_line_start_set == 0 || this->m_line_end_set == 0) {
                if (this->m_pen_locked == 0 && this->m_hurry == 0)
                    sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                clear_stroke();
                this->m_line_start.x = -1;
                this->m_line_start.y = -1;
                this->m_line_end.x = -1;
                this->m_line_end.y = -1;
                return;
            }
            if (this->m_line_end.x == this->m_line_start.x) {
                amida_restore_bg_chars(this);
                int row = 0;
                int col;
                int rowoff = 0;
                for (; row < AMIDA_SCREEN_W; row++) {
                    for (col = 0; col < AMIDA_GRID_H; col++) {
                        (this->m_stroke_grid + rowoff)[col] = 0;
                    }
                    rowoff += AMIDA_GRID_H;
                }
            } else {
                LadderPoint a(m_line_start);
                LadderPoint b(m_line_end);
                int hit;
                if (a.x < b.x) {
                    a.x += AMIDA_RUNG_INSET;
                    b.x -= AMIDA_RUNG_INSET;
                } else {
                    a.x -= AMIDA_RUNG_INSET;
                    b.x += AMIDA_RUNG_INSET;
                }
                {
                    if (probe_rung(a, b) == 1) {
                        if (this->m_pen_locked == 0 && this->m_hurry == 0)
                            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                        clear_stroke();
                        this->m_line_start.x = -1;
                        this->m_line_start.y = -1;
                        this->m_line_end.x = -1;
                        this->m_line_end.y = -1;
                        return;
                    }
                }
                if (this->m_line_start.x < this->m_line_end.x) {
                    u8* row = this->m_ink_grid + this->m_line_end.x * AMIDA_GRID_H;
                    hit = *(row + this->m_line_end.y + (AMIDA_GRID_H + AMIDA_GRID_Y_OFFSET));
                    if (hit == 0) {
                        hit = *(this->m_ink_grid + this->m_line_start.x * AMIDA_GRID_H + this->m_line_start.y
                                - AMIDA_Y_MAX);
                    }
                } else {
                    u8* row = this->m_ink_grid + this->m_line_end.x * AMIDA_GRID_H;
                    hit = *(row + this->m_line_end.y - AMIDA_Y_MAX);
                    if (hit == 0) {
                        hit = *(this->m_ink_grid + this->m_line_start.x * AMIDA_GRID_H + this->m_line_start.y
                                + (AMIDA_GRID_H + AMIDA_GRID_Y_OFFSET));
                    }
                }
                if (hit == 0) {
                    clear_stroke();
                    this->m_line_commit = 1;
                    mg_draw_line(a.x, a.y, b.x, b.y, this->m_line_color, 1);
                    if (a.x < b.x) {
                        mg_draw_line(a.x - 1, a.y, a.x - 1, a.y, this->m_line_color, 1);
                        mg_draw_line(b.x + 1, b.y, b.x + 1, b.y, this->m_line_color, 1);
                    } else {
                        mg_draw_line(a.x + 1, a.y, a.x + 1, a.y, this->m_line_color, 1);
                        mg_draw_line(b.x - 1, b.y, b.x - 1, b.y, this->m_line_color, 1);
                    }
                    this->m_line_commit = 0;
                    amida_save_bg_chars(this);
                    this->m_line_count++;
                    Audio::play_bank2_2_d(NCS_SE_MGT_AMIDA_LINE);
                } else {
                    if (this->m_pen_locked == 0 && this->m_hurry == 0)
                        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                    clear_stroke();
                    this->m_line_start.x = -1;
                    this->m_line_start.y = -1;
                    this->m_line_end.x = -1;
                    this->m_line_end.y = -1;
                    return;
                }
            }
        }
        this->m_pen.x = -1;
        this->m_pen.y = -1;
        this->m_pen_start.x = -1;
        this->m_pen_start.y = -1;
        this->m_line_start_set = 0;
        this->m_line_end_set = 0;
        this->m_pen_tapped = 0;
    }
}

int dScMgAmida_c::probe_rung(LadderPoint from, LadderPoint to)
{
    int start_y, start_x;
    this->m_probe_hit = 0;
    this->m_probe_mode = 1;
    start_y = from.y;
    start_x = from.x;
    this->m_prev.x = start_x;
    this->m_prev.y = start_y;
    mg_draw_line(from.x, from.y, to.x, to.y, this->m_line_color, 1);
    this->m_probe_mode = 0;
    return this->m_probe_hit;
}

int dScMgAmida_c::step_walker(int walker, int dir)
{
    int grid_x, grid_y;
    u8 line_mark;
    u8* walker_mark;

    grid_x = m_walker_cell[walker].x;
    grid_y = m_walker_cell[walker].y + AMIDA_GRID_Y_OFFSET;

    switch (dir) {
        case AMIDA_DIR_UP_LEFT:
            grid_x--;
            grid_y--;
            break;
        case AMIDA_DIR_UP:
            grid_y--;
            break;
        case AMIDA_DIR_UP_RIGHT:
            grid_x++;
            grid_y--;
            break;
        case AMIDA_DIR_LEFT:
            grid_x--;
            break;
        case AMIDA_DIR_RIGHT:
            grid_x++;
            break;
        case AMIDA_DIR_DOWN_LEFT:
            grid_x--;
            grid_y++;
            break;
        case AMIDA_DIR_DOWN:
            grid_y++;
            break;
        case AMIDA_DIR_DOWN_RIGHT:
            grid_x++;
            grid_y++;
            break;
        default:
            return 0;
    }

    {
        u8* marks = (u8*)m_walker_mark;
        line_mark = marks[walker];
        walker_mark = marks + walker;
    }

    if (line_mark >= AMIDA_MARK_LANE) {
        u8 next_mark = *(m_ink_grid + grid_x * AMIDA_GRID_H + grid_y);
        if (next_mark != line_mark)
            return 0;

        m_walker_dir[walker] = dir;
        m_walker_cell[walker].x = grid_x;
        m_walker_cell[walker].y = grid_y - AMIDA_GRID_Y_OFFSET;
        return 1;
    } else {
        int progress_pitch, sound_position;

        if (*(m_ink_grid + grid_x * AMIDA_GRID_H + grid_y) < AMIDA_MARK_LANE)
            return 0;

        m_walker_dir[walker] = dir;
        *walker_mark = *(m_ink_grid + grid_x * AMIDA_GRID_H + grid_y);
        m_walker_cell[walker].x = grid_x;
        m_walker_cell[walker].y = grid_y - AMIDA_GRID_Y_OFFSET;

        progress_pitch = (m_walker_cell[walker].y + AMIDA_WALKER_START_Y) * AMIDA_PROGRESS_MAX
                / (m_line_end_y + AMIDA_WALKER_START_Y);
        sound_position = screen_x_to_pan(m_walker_cell[walker].x << 0xc);
        play_bank2_with_track_params(NCS_SE_MGS_TURN1, AMIDA_SE_TRACK, 0, progress_pitch, sound_position);
        return 1;
    }
}

#pragma push
#pragma opt_strength_reduction off

#pragma opt_common_subs off
void dScMgAmida_c::step_walkers()
{
    char* scene_bytes = (char*)this;
    s32 delay_index;
    s32 walker;
    s32 walker_count;

    for (delay_index = 0; delay_index < (walker_count = m_walker_count);) {
        s32* delay_slot = &((dScMgAmida_c*)(scene_bytes + delay_index * 4))->m_walker_delay[0];
        s32 delay = *delay_slot;
        delay_index++;
        if (delay > 0) {
            *delay_slot = delay - 1;
        }
    }

    walker = 0;
    if (walker_count <= 0) {
        return;
    }

    do {
        if (m_walker_delay[walker] > 0) {
            continue;
        }

        {
            int ent = (int)scene_bytes + walker * 8;
            s32 progress_pitch;
            s32* walker_y = &((dScMgAmida_c*)ent)->m_walker_cell[0].y;
            s32 y = *walker_y;
            s32 goal_y = m_line_end_y;

            if (y > goal_y) {
                u8* done = (u8*)&((dScMgAmida_c*)(scene_bytes + walker))->m_walker_done[0];
                if (*done != 1) {
                    s32 reached_goal = 0;
                    s32* walker_x;
                    s32 x;

                    if (is_preset_lines() != 0) {
                        u32 wanted_goal = m_lane_wants[walker];
                        walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))->m_walker_cell[0].x;
                        x = *walker_x;
                        switch (x) {
                            case AMIDA_LANE0_X:
                                if (m_lane_result[0] == wanted_goal) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[0] = 1;
                                }
                                break;
                            case AMIDA_LANE1_X:
                                if (m_lane_result[1] == wanted_goal) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[1] = 1;
                                }
                                break;
                            case AMIDA_LANE2_X:
                                if (m_lane_result[2] == wanted_goal) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[2] = 1;
                                }
                                break;
                            case AMIDA_LANE3_X:
                                if (m_lane_result[3] == wanted_goal) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[3] = 1;
                                }
                                break;
                        }
                    } else {
                        walker_x = &((dScMgAmida_c*)ent)->m_walker_cell[0].x;
                        x = *walker_x;
                        switch (x) {
                            case AMIDA_LANE0_X:
                                if (m_lane_result[0] == 1) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[0] = 1;
                                }
                                break;
                            case AMIDA_LANE1_X:
                                if (m_lane_result[1] == 1) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[1] = 1;
                                }
                                break;
                            case AMIDA_LANE2_X:
                                if (m_lane_result[2] == 1) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[2] = 1;
                                }
                                break;
                            case AMIDA_LANE3_X:
                                if (m_lane_result[3] == 1) {
                                    reached_goal = 1;
                                } else {
                                    m_lane_flash_flag[3] = 1;
                                }
                                break;
                        }
                    }

                    if (reached_goal == 1) {
                        if (is_preset_lines() != 0) {
                            if (m_round_failed == 0) {
                                play_bank2_at_screen_x(NCS_SE_MGT_AMIDA_OK, *walker_x << 0xc);
                                u32 wanted_goal = m_lane_wants[walker];
                                switch (wanted_goal) {
                                    default:
                                        break;
                                    case AMIDA_GOAL_MARIO:
                                        play_bank2_at_screen_x(NCS_SE_MGT_LUIGI_WRONG_M, *walker_x << 0xc);
                                        break;
                                    case AMIDA_GOAL_LUIGI:
                                        play_bank2_at_screen_x(NCS_SE_MGT_LUIGI_WRONG_L, *walker_x << 0xc);
                                        break;
                                    case AMIDA_GOAL_WARIO:
                                        play_bank2_at_screen_x(NCS_SE_MGT_LUIGI_WRONG_W, *walker_x << 0xc);
                                        break;
                                    case AMIDA_GOAL_YOSHI:
                                        play_bank2_at_screen_x(NCS_SE_MGT_LUIGI_WRONG_Y, *walker_x << 0xc);
                                        break;
                                }
                            } else {
                                play_bank2_at_screen_x(NCS_SE_MGS_MIAILATE, *walker_x << 0xc);
                            }
                            *done = 1;
                            m_walkers_done += 1;
                            if (m_walkers_done < m_walker_count) {
                                continue;
                            }
                            if (m_round_failed == 0) {
                                m_round_count += 1;
                                m_score += 1;
                                if (m_score > MG_COUNTER_MAX) {
                                    m_score = MG_COUNTER_MAX;
                                }
                                m_round_timer = AMIDA_SUCCESS_PAUSE_FRAMES;
                                return;
                            }
                            m_round_timer = AMIDA_FAIL_PAUSE_FRAMES;
                        } else {
                            s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))->m_walker_cell[0].x;
                            s32 speed_mode;
                            play_bank2_at_screen_x(NCS_SE_MGT_AMIDA_OK, *walker_x << 0xc);
                            play_bank2_at_screen_x(NCS_SE_MGS_MVJOY6, *walker_x << 0xc);
                            *done = 1;
                            m_walkers_done += 1;
                            if (m_walkers_done < m_walker_count) {
                                continue;
                            }
                            m_round_count += 1;
                            m_score += 1;
                            if (m_score > MG_COUNTER_MAX) {
                                m_score = MG_COUNTER_MAX;
                            }
                            speed_mode = s_amida_patterns[m_pattern_index].speed_up;
                            switch (speed_mode) {
                                case AMIDA_SPEEDUP_NONE:
                                    break;
                                case AMIDA_SPEEDUP_EVERY_OTHER:
                                    if ((m_round_count % 2) == 0) {
                                        m_scroll_speed += AMIDA_SPEED_STEP;
                                    }
                                    break;
                                case AMIDA_SPEEDUP_EVERY:
                                    m_scroll_speed += AMIDA_SPEED_STEP;
                                    break;
                            }
                            if (m_scroll_speed > AMIDA_SPEED_MAX) {
                                m_scroll_speed = AMIDA_SPEED_MAX;
                            }
                            if (m_round_count >= AMIDA_ROUND_COUNT) {
                                m_result_wait_timer = AMIDA_RESULT_WAIT_FRAMES;
                                m_state = AMIDA_RESULT_WAIT;
                                m_finished = 1;
                                return;
                            }
                            m_state = AMIDA_SETUP;
                        }
                        return;
                    }

                    if (is_preset_lines() != 0) {
                        stop_minigame_sounds(AMIDA_SOUND_FADE_FRAMES);
                        if (m_round_failed == 0) {
                            play_bank2_at_screen_x(NCS_SE_MGS_MIAIMISS, m_walker_cell[walker].x << 0xc);
                        } else {
                            play_bank2_at_screen_x(NCS_SE_MGS_MIAILATE, m_walker_cell[walker].x << 0xc);
                        }
                        *done = 1;
                        m_round_failed = 1;
                        m_walkers_done += 1;
                        if (m_walkers_done >= m_walker_count) {
                            m_round_timer = AMIDA_RESULT_WAIT_FRAMES;
                        }
                        return;
                    }
                    play_bank2_at_screen_x(NCS_SE_MGT_AMIDA_NG, m_walker_cell[walker].x << 0xc);
                    m_result_wait_timer = AMIDA_RESULT_WAIT_FRAMES;
                    m_state = AMIDA_RESULT_WAIT;
                    m_round_failed = 1;
                    return;
                }
                continue;
            }

            if (y < -AMIDA_GRID_Y_OFFSET || y >= AMIDA_Y_MAX) {
                *walker_y += 1;
            } else {
                u8* walker_mark = (u8*)&((dScMgAmida_c*)(scene_bytes + walker))->m_walker_mark[0];
                if (*walker_mark <= 1) {
                    *walker_y = y + 1;
                    if (step_walker(walker, AMIDA_DIR_LEFT) == 0) {
                        step_walker(walker, AMIDA_DIR_RIGHT);
                    }
                } else {
                    progress_pitch = ((y + AMIDA_WALKER_START_Y) * AMIDA_PROGRESS_MAX)
                            / (goal_y + AMIDA_WALKER_START_Y);
                    s32* walker_dir = &((dScMgAmida_c*)(scene_bytes + walker * 4))->m_walker_dir[0];
                    u32 direction = *walker_dir;
                    switch (direction) {
                        default:
                            break;
                        case AMIDA_DIR_UP_LEFT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X + 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x -= 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_UP_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP) == 0
                                       && step_walker(walker, AMIDA_DIR_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN_LEFT) == 0) {
                                if (step_walker(walker, AMIDA_DIR_UP_RIGHT) == 0) {
                                    *walker_dir = AMIDA_DIR_DOWN_RIGHT;
                                }
                            }
                            break;
                        case AMIDA_DIR_UP:
                            if (step_walker(walker, AMIDA_DIR_UP) == 0
                                && step_walker(walker, AMIDA_DIR_UP_LEFT) == 0
                                && step_walker(walker, AMIDA_DIR_UP_RIGHT) == 0
                                && step_walker(walker, AMIDA_DIR_LEFT) == 0) {
                                if (step_walker(walker, AMIDA_DIR_RIGHT) == 0) {
                                    *walker_dir = AMIDA_DIR_DOWN;
                                }
                            }
                            break;
                        case AMIDA_DIR_UP_RIGHT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X - 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x += 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_UP_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP) == 0
                                       && step_walker(walker, AMIDA_DIR_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP_LEFT) == 0) {
                                if (step_walker(walker, AMIDA_DIR_DOWN_RIGHT) == 0) {
                                    *walker_dir = AMIDA_DIR_DOWN_LEFT;
                                }
                            }
                            break;
                        case AMIDA_DIR_LEFT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X + 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x -= 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP) == 0) {
                                if (step_walker(walker, AMIDA_DIR_DOWN) == 0) {
                                    *walker_dir = AMIDA_DIR_RIGHT;
                                }
                            }
                            break;
                        case AMIDA_DIR_RIGHT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X - 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x += 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP) == 0) {
                                if (step_walker(walker, AMIDA_DIR_DOWN) == 0) {
                                    *walker_dir = AMIDA_DIR_LEFT;
                                }
                            }
                            break;
                        case AMIDA_DIR_DOWN_LEFT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X + 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X + 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x -= 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_DOWN_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN) == 0
                                       && step_walker(walker, AMIDA_DIR_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP_LEFT) == 0) {
                                if (step_walker(walker, AMIDA_DIR_DOWN_RIGHT) == 0) {
                                    *walker_dir = AMIDA_DIR_UP_RIGHT;
                                }
                            }
                            break;
                        case AMIDA_DIR_DOWN:
                            if (step_walker(walker, AMIDA_DIR_DOWN) == 0
                                && step_walker(walker, AMIDA_DIR_DOWN_LEFT) == 0
                                && step_walker(walker, AMIDA_DIR_DOWN_RIGHT) == 0
                                && step_walker(walker, AMIDA_DIR_LEFT) == 0) {
                                if (step_walker(walker, AMIDA_DIR_RIGHT) == 0) {
                                    *walker_dir = AMIDA_DIR_UP;
                                }
                            }
                            break;
                        case AMIDA_DIR_DOWN_RIGHT:
                            if (m_walker_cell[walker].x == AMIDA_LANE0_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE1_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE2_X - 1
                                || m_walker_cell[walker].x == AMIDA_LANE3_X - 1) {
                                {
                                    s32* walker_x = &((dScMgAmida_c*)(scene_bytes + walker * 8))
                                                             ->m_walker_cell[0]
                                                             .x;
                                    *walker_x += 1;
                                    *walker_dir = AMIDA_DIR_DOWN;
                                    *walker_mark = 1;
                                    play_bank2_with_track_params(
                                            NCS_SE_MGS_TURN2,
                                            AMIDA_SE_TRACK,
                                            0,
                                            progress_pitch,
                                            screen_x_to_pan(*walker_x << 0xc)
                                    );
                                }
                            } else if (step_walker(walker, AMIDA_DIR_DOWN_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN) == 0
                                       && step_walker(walker, AMIDA_DIR_RIGHT) == 0
                                       && step_walker(walker, AMIDA_DIR_DOWN_LEFT) == 0
                                       && step_walker(walker, AMIDA_DIR_UP_RIGHT) == 0) {
                                *walker_dir = AMIDA_DIR_UP_LEFT;
                            }
                            break;
                    }
                }
            }
        }
    } while (++walker < m_walker_count);
}
#pragma pop

void amida_restore_bg_chars(void*)
{
    char* main_chars = (char*)G2_GetBG0CharPtr();
    MI_CpuCopy16((char*)G2_GetBG0CharPtr() + AMIDA_BG_CHAR_SAVE, main_chars, AMIDA_BG_CHAR_BYTES);
    char* sub_chars = (char*)G2S_GetBG0CharPtr();
    MI_CpuCopy16((char*)G2S_GetBG0CharPtr() + AMIDA_BG_CHAR_BYTES, sub_chars, AMIDA_BG_CHAR_BYTES);
}

void amida_save_bg_chars(void*)
{
    char* main_chars = (char*)G2_GetBG0CharPtr() + AMIDA_BG_CHAR_SAVE;
    MI_CpuCopy16(G2_GetBG0CharPtr(), main_chars, AMIDA_BG_CHAR_BYTES);
    char* sub_chars = (char*)G2S_GetBG0CharPtr() + AMIDA_BG_CHAR_BYTES;
    MI_CpuCopy16(G2S_GetBG0CharPtr(), sub_chars, AMIDA_BG_CHAR_BYTES);
}

void dScMgAmida_c::init_walkers()
{
    int i;
    int j;
    int k;
    int pick;
    int lane;
    u32 rand;
    int again;
    u8 seen_now[AMIDA_NUM_LANES];
    u8 seen_before[AMIDA_NUM_LANES];

    this->m_hurry = 0;
    if (this->is_preset_lines() != 0) {
        again = 1;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            this->m_lane_perm[i] = i;
        }
        do {
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                rand = (u32)random_int_internal(&g_minigame_rng.value) >> 16;
                pick = ((rand & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                lane = this->m_lane_perm[k];
                this->m_lane_perm[k] = this->m_lane_perm[pick];
                this->m_lane_perm[pick] = lane;
            }
            if (this->m_round_count == 0) {
                again = 0;
                switch (this->m_pattern_index) {
                    case 0:
                        this->m_lane_wants[0] = AMIDA_GOAL_MARIO;
                        this->m_lane_wants[1] = AMIDA_GOAL_MARIO;
                        this->m_lane_wants[2] = AMIDA_GOAL_YOSHI;
                        this->m_lane_wants[3] = AMIDA_GOAL_YOSHI;
                        break;
                    case 1:
                    case 3:
                    case 5:
                        this->m_lane_wants[0] = AMIDA_GOAL_MARIO;
                        this->m_lane_wants[1] = AMIDA_GOAL_MARIO;
                        this->m_lane_wants[2] = AMIDA_GOAL_LUIGI;
                        this->m_lane_wants[3] = AMIDA_GOAL_YOSHI;
                        break;
                    default:
                        for (i = 0; i < AMIDA_NUM_LANES; i++) {
                            this->m_lane_wants[i] = i;
                        }
                        break;
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    s_amida_lane_targets[this->m_lane_perm[j]] = this->m_lane_wants[j];
                }
            } else {
                for (i = 0; i < AMIDA_NUM_LANES; i++) {
                    s_amida_lane_saved[i] = s_amida_lane_targets[i];
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    s_amida_lane_targets[this->m_lane_perm[j]] = this->m_lane_wants[j];
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    if (s_amida_lane_saved[j] != s_amida_lane_targets[j]) {
                        again = 0;
                        break;
                    }
                }
            }
        } while (again == 1);
    } else if (this->m_walker_count == 1) {
        if (this->m_round_count == 0) {
            pick = MG_RAND(AMIDA_NUM_LANES);
            lane = this->m_lane_perm[0];
            this->m_lane_perm[0] = this->m_lane_perm[pick];
            this->m_lane_perm[pick] = lane;
        } else {
            pick = MG_RAND(AMIDA_NUM_LANES - 1) + 1;
            lane = this->m_lane_perm[0];
            this->m_lane_perm[0] = this->m_lane_perm[pick];
            this->m_lane_perm[pick] = lane;
        }
    } else {
        again = 1;
        for (int n = 0; n < AMIDA_NUM_LANES; n++) {
            seen_before[n] = 0;
        }
        for (j = 0; j < this->m_walker_count; j++) {
            seen_before[this->m_lane_perm[j]] = 1;
        }
        do {
            for (int n = 0; n < AMIDA_NUM_LANES; n++) {
                seen_now[n] = 0;
            }
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                this->m_lane_perm[i] = i;
            }
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                rand = (u32)random_int_internal(&g_minigame_rng.value) >> 16;
                pick = ((rand & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                lane = this->m_lane_perm[k];
                this->m_lane_perm[k] = this->m_lane_perm[pick];
                this->m_lane_perm[pick] = lane;
            }
            for (j = 0; j < this->m_walker_count; j++) {
                seen_now[this->m_lane_perm[j]] = 1;
            }
            if (this->m_round_count == 0) {
                again = 0;
            } else {
                for (int n = 0; n < AMIDA_NUM_LANES; n++) {
                    if (seen_now[n] != seen_before[n]) {
                        again = 0;
                        break;
                    }
                }
            }
        } while (again == 1);
    }

    for (i = 0; i < AMIDA_NUM_LANES; i++) {
        if (this->is_preset_lines() != 0) {
            this->m_walker_delay[i] = 0;
        } else {
            this->m_walker_delay[i]
                    = i * s_amida_patterns[this->m_pattern_index].walker_stagger * AMIDA_SECOND_FRAMES;
        }
        this->m_walker_cell[i].x = (this->m_lane_perm[i] << 6) + AMIDA_LANE0_X;
        if (this->is_preset_lines() != 0) {
            this->m_walker_cell[i].y = -AMIDA_WALKER_START_Y_V2;
        } else {
            this->m_walker_cell[i].y = -AMIDA_WALKER_START_Y;
        }
        this->m_walker_dir[i] = -1;
        this->m_walker_mark[i] = 0;
        this->m_walker_done[i] = 0;
    }
    this->m_walkers_done = 0;
    this->m_round_timer = 0;
}

void dScMgAmida_c::setup_round()
{
    int level;
    int shuffle;
    AmidaInitialRungs rungs;
    int skip[AMIDA_NUM_RUNGS];

    m_finished = 0;
    m_round_failed = 0;

    if (m_score > MG_COUNTER_MAX) {
        m_score = MG_COUNTER_MAX;
    }
    shuffle = 0;

    level = m_level;
    if (is_preset_lines() != 0) {
        if (m_level >= AMIDA_V2_LAST_PATTERN) {
            level = AMIDA_V2_LAST_PATTERN;
            shuffle = 1;
        }
    } else if (level >= AMIDA_LEVEL_SHUFFLE) {
        shuffle = 1;
        level = MG_RAND(AMIDA_RANDOM_PATTERN_COUNT) + AMIDA_RANDOM_PATTERN_FIRST;
        if (level == m_pattern_index) {
            level = AMIDA_LAST_PATTERN;
        }
    }
    m_pattern_index = level;

    if (is_preset_lines() != 0) {
        m_walker_count = AMIDA_NUM_LANES;
    } else {
        m_walker_count = s_amida_patterns[m_pattern_index].walker_count;
    }

    m_scroll_speed = ((s_amida_patterns[m_pattern_index].speed - 1) * AMIDA_SPEED_STEP) + AMIDA_SPEED_BASE;

    {
        u32 stage = m_level;
        if (stage >= AMIDA_SPEED_UP_FIRST_STAGE) {
            m_scroll_speed = (int)((stage / AMIDA_STAGES_PER_STEP - 1) * AMIDA_SPEED_STEP) + m_scroll_speed;
            if (m_scroll_speed > AMIDA_SPEED_MAX) {
                m_scroll_speed = AMIDA_SPEED_MAX;
            }
        }
    }

    {
        void* chars;
        volatile u16 fill_main;
        volatile u16 fill_sub;
        chars = G2_GetBG0CharPtr();
        fill_main = 0;
        MI_CpuFill16(chars, fill_main, AMIDA_BG_CHAR_BYTES);
        chars = G2S_GetBG0CharPtr();
        fill_sub = 0;
        MI_CpuFill16(chars, fill_sub, AMIDA_BG_CHAR_BYTES);
    }

    m_line_start.x = -1;
    m_line_start.y = -1;
    m_line_end.x = -1;
    m_line_end.y = -1;
    m_pen.x = -1;
    m_pen.y = -1;
    m_pen_start.x = -1;
    m_pen_start.y = -1;

    {
        int i;
        m_line_start_set = 0;
        m_line_end_set = 0;
        m_probe_mode = 0;
        m_probe_hit = 0;
        m_pen_tapped = 0;
        m_pen_sound_handle = 0;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            m_lane_perm[i] = i;
        }
    }

    m_round_count = 0;
    init_walkers();
    shuffle_goals(s_amida_patterns[m_pattern_index].goal_shuffle);
    mg_set_top_screen_y_offset(AMIDA_TOP_SCREEN_Y_OFFSET);

    m_setup_ink = 1;
    m_line_count = 1;

    {
        int i, j, off;
        for (i = 0, off = 0; i < AMIDA_SCREEN_W; i++, off += AMIDA_GRID_H) {
            for (j = 0; j < AMIDA_GRID_H; j++) {
                *(m_stroke_grid + off + j) = 0;
                *(m_ink_grid + off + j) = 0;
            }
        }
    }

    if (is_preset_lines() != 0) {
        mg_draw_line(AMIDA_LANE0_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE0_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE1_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE1_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE2_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE2_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE3_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE3_X, m_line_end_y, m_line_color, 1);
    } else {
        mg_draw_line(AMIDA_LANE0_X, -AMIDA_WALKER_START_Y, AMIDA_LANE0_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE1_X, -AMIDA_WALKER_START_Y, AMIDA_LANE1_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE2_X, -AMIDA_WALKER_START_Y, AMIDA_LANE2_X, m_line_end_y, m_line_color, 1);
        mg_draw_line(AMIDA_LANE3_X, -AMIDA_WALKER_START_Y, AMIDA_LANE3_X, m_line_end_y, m_line_color, 1);
    }

    m_line_count++;
    rungs = s_amida_initial_rung_positions;

    {
        int i;
        for (i = 0; i < AMIDA_NUM_RUNGS; i++) {
            skip[i] = 0;
        }
    }

    if (shuffle == 1) {
        if (is_preset_lines() != 0) {
            int remaining = 3;
            do {
                int idx = MG_RAND(AMIDA_NUM_RUNGS);
                if (skip[idx] == 0) {
                    remaining--;
                    skip[idx] = 1;
                }
            } while (remaining > 0);
        } else {
            int sel = s_amida_patterns[m_pattern_index].rung_skip;
            switch (sel) {
                case AMIDA_RUNGS_NONE:
                    break;
                case AMIDA_RUNGS_FIVE:
                    skip[MG_RAND(5)] = 1;
                    break;
                case AMIDA_RUNGS_ELEVEN: {
                    int count = MG_RAND(3) + 1;
                    int j = 0;
                    if (count > 0) {
                        do {
                            skip[MG_RAND(AMIDA_NUM_RUNGS)] = 1;
                            j++;
                        } while (j < count);
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    {
        int sel2;
        if (is_preset_lines() != 0) {
            switch (m_pattern_index) {
                case 0:
                case 1:
                case 2:
                    sel2 = AMIDA_RUNGS_NONE;
                    break;
                case 3:
                case 4:
                    sel2 = AMIDA_RUNGS_FIVE;
                    break;
                default:
                    sel2 = AMIDA_RUNGS_ELEVEN;
                    break;
            }
        } else {
            sel2 = s_amida_patterns[m_pattern_index].rung_skip;
        }

        switch (sel2) {
            case AMIDA_RUNGS_NONE:
                break;
            case AMIDA_RUNGS_FIVE: {
                int i;
                for (i = 0; i < 5; i++) {
                    if (skip[i] == 0) {
                        int x = rungs.e[i].x;
                        int y = rungs.e[i].y - AMIDA_RUNG_Y_OFFSET;
                        mg_draw_line(x, y, x + AMIDA_LANE_PITCH, y, m_line_color, 1);
                    }
                }
                break;
            }
            case AMIDA_RUNGS_ELEVEN:
            case 3: {
                int i;
                for (i = 0; i < AMIDA_NUM_RUNGS; i++) {
                    if (skip[i] == 0) {
                        int x = rungs.e[i].x;
                        int y = rungs.e[i].y - AMIDA_RUNG_Y_OFFSET;
                        mg_draw_line(x, y, x + AMIDA_LANE_PITCH, y, m_line_color, 1);
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    m_line_count++;
    if (is_preset_lines() == 0) {
        int v = s_amida_patterns[m_pattern_index].extra_rungs;
        if (v != 0 && v == 1) {
            mg_draw_line(
                    AMIDA_LANE1_X,
                    AMIDA_EXTRA_RUNG_MID_Y,
                    AMIDA_LANE2_X,
                    AMIDA_EXTRA_RUNG_MID_Y,
                    m_line_color,
                    1
            );
            mg_draw_line(
                    AMIDA_LANE0_X,
                    AMIDA_EXTRA_RUNG_SIDE_Y,
                    AMIDA_LANE1_X,
                    AMIDA_EXTRA_RUNG_SIDE_Y,
                    m_line_color,
                    1
            );
            mg_draw_line(
                    AMIDA_LANE2_X,
                    AMIDA_EXTRA_RUNG_SIDE_Y,
                    AMIDA_LANE3_X,
                    AMIDA_EXTRA_RUNG_SIDE_Y,
                    m_line_color,
                    1
            );
        }
    }

    m_setup_ink = 0;
    m_line_count++;
    {
        int i, j, off;
        for (i = 0, off = 0; i < AMIDA_SCREEN_W; i++, off += AMIDA_GRID_H) {
            for (j = 0; j < AMIDA_GRID_H; j++) {
                *(m_stroke_grid + off + j) = 0;
            }
        }
    }

    amida_save_bg_chars(this);
    m_unused_round_flag = 1;
    G2_BlendNone();
    G2S_SetBlendAlpha(GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, AMIDA_BLEND_EV1, AMIDA_BLEND_EV2);
    mg_show_banner(MG_BANNER_LEVEL, AMIDA_BANNER_X, AMIDA_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    m_start_banner_timer = AMIDA_BANNER_FRAMES;
    m_state = AMIDA_PLAYING;
    {
        int i = 0;
        for (; i < AMIDA_NUM_LANES; i++) {
            m_lane_flash_timer[i] = 0;
            m_lane_flash_frame[i] = 0;
            m_lane_flash_flag[i] = 0;
            m_lane_anim_timer[i] = 0;
            m_lane_anim_frame[i] = 0;
        }
        m_bg_scroll_phase = 0;
        m_end_delay_timer = 0;
        m_edge_boost_count = 0;
        m_edge_boost = 0;
        m_hurry = 0;
        m_pen_locked = 0;
        {
            int lane = 0;
            for (; lane < AMIDA_NUM_LANES; lane++) {
                m_lane_pos[lane].x = (lane * AMIDA_LANE_PITCH + AMIDA_LANE0_X) << 12;
                m_lane_pos[lane].y = FX32_CONST(176);
                m_lane_vel[lane].x = 0;
                m_lane_vel[lane].y = 0;
            }
            m_finale_timer = 0;
            {
                int v;
                for (v = 0; v < AMIDA_NUM_PIECES; v++) {
                    m_pieces[v].active = 0;
                    m_pieces[v].timer = 0;
                }
            }
        }
    }
}

void dScMgAmida_c::render_board()
{
    int i;
    int y;

    i = 0;
    y = AMIDA_LANE0_X;
    for (; i < AMIDA_NUM_LANES; y += AMIDA_LANE_PITCH, i++) {
        if (m_lane_result[i] != 0) {
            m_lane_anim_timer[i]++;
            if (m_lane_anim_timer[i] >= AMIDA_ANIM_STEP_FRAMES) {
                m_lane_anim_timer[i] = 0;
                m_lane_anim_frame[i]++;
                if (m_lane_anim_frame[i] >= AMIDA_ANIM_FRAMES)
                    m_lane_anim_frame[i] = 0;
            }
            mg_render_sprite_both(
                    s_amida_lane_anim_sprites[m_lane_anim_frame[i]],
                    m_lane_pos[i].x >> 12,
                    (m_lane_pos[i].y >> 12) - AMIDA_LANE_SPRITE_DY,
                    -1,
                    0
            );
        } else {
            AmidaBoardFrames frames;
            if (m_lane_flash_flag[i] == 0) {
                m_lane_flash_timer[i]++;
                if (m_lane_flash_frame[i] >= AMIDA_FLASH_FRAMES) {
                    if (m_lane_flash_timer[i] >= AMIDA_FLASH_HOLD) {
                        m_lane_flash_timer[i] = 0;
                        m_lane_flash_frame[i] = 0;
                    }
                } else if (m_lane_flash_timer[i] >= AMIDA_FLASH_STEP) {
                    m_lane_flash_timer[i] = 0;
                    m_lane_flash_frame[i]++;
                }
            } else {
                m_lane_flash_timer[i]++;
                if (m_lane_flash_frame[i] >= AMIDA_FLASH_FRAMES) {
                    if (m_lane_flash_timer[i] >= AMIDA_FLASH_HOLD_FAST) {
                        m_lane_flash_timer[i] = 0;
                        m_lane_flash_frame[i] = 0;
                    }
                } else if (m_lane_flash_timer[i] >= AMIDA_FLASH_STEP_FAST) {
                    m_lane_flash_timer[i] = 0;
                    m_lane_flash_frame[i]++;
                }
            }
            frames = s_amida_board_animation_frames;
            mg_render_sprite_both(
                    s_amida_board_anim_sprites[frames.a[m_lane_flash_frame[i]]],
                    y,
                    AMIDA_BOARD_SPRITE_Y,
                    -1,
                    0
            );
        }
    }
    {
        int j;
        for (j = 0; j < m_walker_count; j++) {
            mg_render_sprite_both(s_amida_walker_sprite, m_walker_cell[j].x, m_walker_cell[j].y, -1, 0);
        }
    }
    mg_render_sprite_both(s_amida_side_sprite, AMIDA_SIDE_LEFT_X, AMIDA_SIDE_Y, -1, 0);
    mg_render_sprite_both(s_amida_side_sprite, AMIDA_SIDE_RIGHT_X, AMIDA_SIDE_Y, -1, 0);
}

void dScMgAmida_c::render_board_alt()
{
    int i;
    int j;
    int x;
    if (m_hurry == 0) {
        mg_render_sprite_both(s_amida_hurry_button_sprite, AMIDA_HURRY_BUTTON_X, AMIDA_HURRY_BUTTON_Y, -1, 0);
    }
    for (i = 0; i < AMIDA_NUM_LANES; i++) {
        mg_render_sprite_both(
                s_amida_lane_want_sprites[m_lane_wants[i]], m_walker_cell[i].x, m_walker_cell[i].y, -1, 0
        );
    }
    j = 0;
    x = AMIDA_LANE0_X;
    for (; j < AMIDA_NUM_LANES; x += AMIDA_LANE_PITCH, j++) {
        mg_render_sprite_both(s_amida_lane_result_sprites[m_lane_result[j]], x, AMIDA_GOAL_ROW_Y, -1, 0);
    }
}
s32 dScMgAmida_c::render()
{
    m_bg_scroll_phase += DEG(1.0546875);
    {
        u16 idx = m_bg_scroll_phase;
        int sine = FX_SinIdx(idx >> 4);
        int off = sine / 0x100;
        set_sub_bg2_offset(off, 0);
    }
    draw_score_tally(AMIDA_TALLY_X, AMIDA_TALLY_Y, 1);

    if (m_state == AMIDA_FINALE && m_end_delay_timer == 0) {
        g_main_screen_layers &= ~DISPLAY_LAYER_BG0;
        g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
        if (is_preset_lines() == 0 && m_finished == 1) {
            int i;
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                if (m_lane_result[i] != 0) {
                    m_lane_anim_timer[i]++;
                    amida_render_periods periods = s_amida_render_periods;
                    if (m_lane_anim_timer[i] >= periods.values[i]) {
                        m_lane_anim_timer[i] = 0;
                        m_lane_anim_frame[i]++;
                        if (m_lane_anim_frame[i] >= AMIDA_ANIM_FRAMES)
                            m_lane_anim_frame[i] = 0;
                    }
                    mg_render_sprite_both(
                            s_amida_lane_anim_sprites[m_lane_anim_frame[i]],
                            m_lane_pos[i].x >> 12,
                            (m_lane_pos[i].y >> 12) - AMIDA_LANE_SPRITE_DY,
                            -1,
                            0
                    );
                }
            }

            int piece;
            for (piece = 0; piece < AMIDA_NUM_PIECES; piece++) {
                if (m_pieces[piece].active != 0) {
                    mg_render_sprite_both(
                            s_amida_piece_sprites[m_pieces[piece].timer / 4],
                            m_pieces[piece].pos.x >> 12,
                            m_pieces[piece].pos.y >> 12,
                            -1,
                            0
                    );
                }
            }
        }
        return 1;
    } else {
        g_main_screen_layers |= DISPLAY_LAYER_BG0;
        g_sub_screen_layers |= DISPLAY_LAYER_BG0;
        if (is_preset_lines() != 0) {
            render_board_alt();
        } else {
            render_board();
        }
        return 1;
    }
}

s32 dScMgAmida_c::behavior()
{
    int piece;
    int speed;
    int steps;
    int k;
    int accum;
    int touch_slot, touched;
    int lane;
    int j;
    int slot;
    u32 randA, randB;
    u32 randBits15, randAngle15;
    s16 cosA;
    int idx_a;
    int cosB, sinA;

    switch (m_state) {
        case AMIDA_SETUP:
            if (m_finished == 1) {
                setup_round();
            } else if (m_round_failed == 1) {
                setup_round();
            } else {
                init_walkers();
            }
            m_state = AMIDA_PLAYING;
        case AMIDA_PLAYING:
            check_edge_boost();
            check_hurry_button();
            handle_pen();
            if (is_preset_lines() != 0) {
                if (m_hurry == 1) {
                    m_scroll_accum += m_round_count * AMIDA_SPEED_STEP + AMIDA_HURRY_SPEED_BASE;
                }
            } else if (m_edge_boost == 1) {
                m_scroll_accum += AMIDA_SPEED_MAX;
            } else {
                m_scroll_accum += m_scroll_speed;
            }
            accum = m_scroll_accum;
            m_scroll_accum &= AMIDA_ACCUM_MASK;
            steps = accum / 16;
            if (is_preset_lines() == 0 || m_hurry != 0) {
                if (m_round_timer > 0) {
                    m_round_timer -= 1;
                    if (m_round_timer == 0) {
                        if (m_round_failed == 1) {
                            m_result_wait_timer = AMIDA_RESULT_WAIT_FRAMES;
                            m_state = AMIDA_RESULT_WAIT;
                        } else if (m_round_count < AMIDA_ROUND_COUNT) {
                            m_state = AMIDA_SETUP;
                        } else {
                            m_result_wait_timer = AMIDA_RESULT_WAIT_FRAMES;
                            m_state = AMIDA_RESULT_WAIT;
                            m_finished = 1;
                        }
                    }
                }
                k = 0;
                if (steps > 0) {
                    do {
                        if (m_state != AMIDA_PLAYING)
                            break;
                        step_walkers();
                        k++;
                    } while (k < steps);
                }
            }
            if (m_start_banner_timer > 0) {
                m_start_banner_timer -= 1;
                if (m_start_banner_timer <= 0) {
                    free_gfx_slots_by_id(MG_BANNER_LEVEL);
                    if (m_prompt_blink_count == 0) {
                        m_prompt_enabled = 1;
                        m_prompt_blink_count = 1;
                        m_prompt_blink_timer = 0;
                    }
                }
            }
            mg_submit_score(m_score);
            m_hud_score = m_score;
            break;
        case AMIDA_RESULT_WAIT:
            m_edge_boost = 0;
            if (is_preset_lines() != 0) {
                if (m_result_wait_timer > 0)
                    m_result_wait_timer -= 1;
            } else {
                if (m_result_wait_timer > 0)
                    m_result_wait_timer -= 1;
            }
            if (m_result_wait_timer != 0)
                break;
            m_prompt_enabled = 0;
            if (m_finished == 1) {
                m_state = AMIDA_FINALE;
                mg_set_shared_state(MG_STATE_ROUND_CLEAR);
            } else {
                m_state = AMIDA_FINALE;
                mg_set_shared_state(MG_STATE_GAME_OVER);
                m_end_delay_timer = AMIDA_END_DELAY_FRAMES;
                m_finale_timer = 0;
            }
            break;
        case AMIDA_FINALE:
            if (m_end_delay_timer > 0)
                m_end_delay_timer -= 1;
            touched = 0;
            touch_slot = g_active_player_slot;
            if (g_touch_info[touch_slot].held != 0) {
                if (g_touch_info[touch_slot].edge != 0)
                    touched = 1;
            }
            if (touched != 0)
                m_end_delay_timer = 0;
            if (is_preset_lines() != 0)
                break;
            if (m_finished != 1)
                break;
            m_finale_timer += 1;
            lane = 0;
            do {
                m_lane_vel[lane].y -= FX32_CONST(0.0625);
                m_lane_pos[lane].x += m_lane_vel[lane].x;
                m_lane_pos[lane].y += m_lane_vel[lane].y;
                lane++;
            } while (lane < AMIDA_NUM_LANES);

            for (piece = 0; piece < AMIDA_NUM_PIECES; piece++) {
                if (m_pieces[piece].active != 0) {
                    m_pieces[piece].pos.x += m_pieces[piece].vel.x;
                    m_pieces[piece].pos.y += m_pieces[piece].vel.y;

                    speed = ((const FxVec2*)&m_pieces[piece].vel)->vec_length();
                    speed = speed * 7 / 8;
                    if (m_pieces[piece].vel.normalize() != 0)
                        m_pieces[piece].vel.scale_by(speed);
                    m_pieces[piece].timer += 1;
                    if (m_pieces[piece].timer >= AMIDA_PIECE_LIFE)
                        m_pieces[piece].active = 0;
                }
            }

            for (j = 0; j < AMIDA_NUM_LANES; j++) {
                if (m_lane_result[j] != 0) {
                    slot = 0;
                    do {
                        if (m_pieces[slot].active != 1) {
                            randA = random_int_internal(&g_minigame_rng.value);
                            randB = random_int_internal(&g_minigame_rng.value);
                            randBits15 = (randB >> 16) & AMIDA_RAND_15_MASK;
                            randAngle15 = (randA >> 16) & AMIDA_RAND_15_MASK;
                            cosB = FX_CosIdx((int)((randBits15 << 15) >> 16) >> 4);
                            idx_a = (int)((randAngle15 << 17) >> 16) >> 4;
                            cosA = FX_CosIdx(idx_a);
                            {
                                m_pieces[slot].pos.x = FX_MUL(cosB, FX_MUL(FX32_CONST(8), cosA));
                                sinA = FX_SinIdx(idx_a);
                                m_pieces[slot].pos.y = FX_MUL(cosB, FX_MUL(FX32_CONST(8), sinA));
                                m_pieces[slot].pos.x += m_lane_pos[j].x;
                                m_pieces[slot].pos.y += m_lane_pos[j].y;

                                m_pieces[slot].vel.x = FX_MUL(cosB, FX_MUL(FX32_ONE, (int)cosA));
                                m_pieces[slot].vel.y = FX_MUL(cosB, FX_MUL(FX32_ONE, sinA));
                            }
                            m_pieces[slot].vel.y -= FX32_CONST(0.25);
                            m_pieces[slot].active = 1;
                            m_pieces[slot].timer = 0;
                            break;
                        }
                        slot++;
                    } while (slot < AMIDA_NUM_PIECES);
                }
            }
            break;
    }
    return 1;
}

void dScMgAmida_c::start_round(int arg)
{
    if (arg == MG_STATE_ROUND_CLEAR) {
        if (m_level < AMIDA_LEVEL_LIMIT) {
            m_level = m_level + 1;
            if (m_level > AMIDA_LEVEL_MAX)
                m_level = AMIDA_LEVEL_MAX;
        }
    } else {
        m_score = 0;
        m_level = 0;
        if (m_level > AMIDA_LEVEL_MAX)
            m_level = AMIDA_LEVEL_MAX;
        mg_submit_score(m_score);
        m_hud_score = m_score;
    }
    setup_round();
}

s32 dScMgAmida_c::init_resources()
{
    volatile u16 fill_main;
    volatile u16 fill_sub;
    void* file;

    m_stroke_grid = (u8*)Memory::allocate(AMIDA_GRID_BYTES);
    m_ink_grid = (u8*)Memory::allocate(AMIDA_GRID_BYTES);

    if (is_preset_lines() != 0) {
        m_line_end_y = AMIDA_LINE_END_Y_V2;
        m_line_color = AMIDA_INK_COLOR;
    } else {
        m_line_end_y = AMIDA_Y_MAX;
        m_line_color = AMIDA_INK_COLOR;
    }

    g_frame_step = 1;
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x9000,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_23
    );
    G2_BG0Mosaic(0);
    G2_SetBG0Offset(0, 0);
    G2_SetBG0Priority(1);

    file = G2_GetBG0CharPtr();
    fill_main = 0;
    MI_CpuFill16(file, fill_main, AMIDA_BG_CHAR_BYTES);

    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x1000,
            GX_BG_CHARBASE_0x14000,
            GX_BG_EXTPLTT_23
    );
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(1);

    file = G2S_GetBG0CharPtr();
    fill_sub = 0;
    MI_CpuFill16(file, fill_sub, AMIDA_BG_CHAR_BYTES);

    init_brush(1, 0, AMIDA_INK_COLOR);

    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x0c000
    );
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(AMIDA_BG_PRIORITY_BACK);

    if (is_preset_lines() != 0) {
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCG_BIN, G2_GetBG3CharPtr());
        file = load_file(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCL_BIN);
        DC_FlushRange(file, AMIDA_BG_PALETTE_BYTES);
        GX_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        deallocate(file);
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NSC_BIN, G2_GetBG3ScrPtr());
    } else {
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA1_NCG_BIN, G2_GetBG3CharPtr());
        file = load_file(ASSET_D_2D_MG_BG_AMIDA1_NCL_BIN);
        DC_FlushRange(file, AMIDA_BG_PALETTE_BYTES);
        GX_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        deallocate(file);
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA1_NSC_BIN, G2_GetBG3ScrPtr());
    }

    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x0c000
    );
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(0);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x0c000
    );
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(AMIDA_BG_PRIORITY_BACK);

    if (is_preset_lines() != 0) {
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCG_BIN, G2S_GetBG3CharPtr());
        file = load_file(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCL_BIN);
        GXS_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        deallocate(file);
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NSC_BIN, G2S_GetBG3ScrPtr());
        g_main_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
        g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
    } else {
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA2_NCG_BIN, G2S_GetBG3CharPtr());
        file = load_file(ASSET_D_2D_MG_BG_AMIDA2_NCL_BIN);
        GXS_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        deallocate(file);
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA2_2_NSC_BIN, G2S_GetBG2ScrPtr());
        load_compressed_file_at(ASSET_D_2D_MG_BG_AMIDA2_1_NSC_BIN, G2S_GetBG3ScrPtr());
        G2_BlendNone();
        G2S_SetBlendAlpha(GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, AMIDA_BLEND_EV1, AMIDA_BLEND_EV2);
        g_main_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
        g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    }

    if (is_preset_lines() != 0) {
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN, G2_GetOBJCharPtr());
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN, G2_GetOBJCharPtr());
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN, G2_GetOBJCharPtr());
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN, G2_GetOBJCharPtr());
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN, G2S_GetOBJCharPtr());
        } else {
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN, G2_GetOBJCharPtr());
            load_compressed_file_at(ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN, G2S_GetOBJCharPtr());
        }
        file = load_file(ASSET_D_2D_MG_AMIDA_FACE_NCL_BIN);
        GX_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        GXS_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        deallocate(file);
    } else {
        load_compressed_file_at(ASSET_D_2D_MG_AMIDA_NCG_BIN, G2_GetOBJCharPtr());
        load_compressed_file_at(ASSET_D_2D_MG_AMIDA_NCG_BIN, G2S_GetOBJCharPtr());
        file = load_file(ASSET_D_2D_MG_AMIDA_NCL_BIN);
        GX_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        GXS_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        deallocate(file);
    }

    m_pattern_index = 0;
    m_score = m_level * AMIDA_ROUND_COUNT;
    setup_round();
    return 1;
}

void dScMgAmida_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success != FBASE_PROCESS_SUCCESS)
        return;
    Memory::deallocate(m_stroke_grid);
    Memory::deallocate(m_ink_grid);
    dScMgBase_c::after_cleanup_resources(vf_success);
}

void* d_sc_mg_amida_c_class_init(void)
{
    return new dScMgAmida_c;
}

int s_amida_option_ncg_by_language[5] = {
    ASSET_D_2D_MG_OPTION_NCG_BIN,   ASSET_D_2D_MG_OPTION_S_NCG_BIN, ASSET_D_2D_MG_OPTION_F_NCG_BIN,
    ASSET_D_2D_MG_OPTION_G_NCG_BIN, ASSET_D_2D_MG_OPTION_I_NCG_BIN,
};

AmidaBoardFrames s_amida_board_animation_frames = { { 0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0 } };

amida_render_periods s_amida_render_periods = { { 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1 } };

AmidaInitialRungs s_amida_initial_rung_positions = { {
        { 32, -135 },
        { 160, -135 },
        { 96, -90 },
        { 32, -45 },
        { 160, -45 },
        { 96, -120 },
        { 32, -105 },
        { 160, -105 },
        { 32, -75 },
        { 160, -75 },
        { 96, -60 },
} };

extern "C" {
BaseSpawnInfo<void> g_profile_mg_amida = { d_sc_mg_amida_c_class_init, 371, 371 };
}
