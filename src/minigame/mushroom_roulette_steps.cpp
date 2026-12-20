enum DScMgRouletteCAssetId {
    ASSET_D_2D_MG_BG_ROULETTE_NCG_BIN = 0x006f,
    ASSET_D_2D_MG_BG_ROULETTE_NCL_BIN = 0x0070,
    ASSET_D_2D_MG_BG_ROULETTE_NSC_BIN = 0x0071,
    ASSET_D_2D_MG_ROULETTE_NCG_BIN = 0x00e9,
    ASSET_D_2D_MG_ROULETTE_NCL_BIN = 0x00ea,
    ASSET_D_2D_YAKU_NSC_BIN = 0x01e4
};

#define ROULETTE_PHASE_DEAL        1
#define ROULETTE_PHASE_BET         2
#define ROULETTE_PHASE_SPIN        3
#define ROULETTE_PHASE_RESULT      4
#define ROULETTE_PHASE_STRIPS      5
#define ROULETTE_PHASE_DEALER_WAIT 6
#define ROULETTE_PHASE_COINS_DELAY 7
#define ROULETTE_PHASE_COINS_START 8
#define ROULETTE_PHASE_COINS_WAIT  9
#define ROULETTE_DEAL_INTERVAL     8
#define ROULETTE_BET_FRAMES        600
#define ROULETTE_RESULT_DELAY      90
#define ROULETTE_DEALER_DELAY      60
#define ROULETTE_START_DELAY       10
#define ROULETTE_MAX_RACERS        5
#define ROULETTE_RACER_SCALE_SLOW  0x80
#define ROULETTE_RACER_SCALE_FAST  0x100
#define ROULETTE_SUB_BG_PRIORITY   2
#define ROULETTE_HOP_FRAMES        20
#define ROULETTE_GRAB_RADIUS       8
#define ROULETTE_STRIP_SINGLE      0
#define ROULETTE_STRIP_PAIR        1
#define ROULETTE_STRIP_QUAD        2
#define ROULETTE_STRIP_HALF        3
#define ROULETTE_STRIP_TEXT_SPRITE 20
#define ROULETTE_STRIP_LABEL_X     0xc
#define ROULETTE_STRIP_MULT_X      0x1e
#define ROULETTE_STRIP_RACER_X     32
#define ROULETTE_STRIP_COUNT_X     0x2e
#define ROULETTE_STRIP_ROW_DY      0x10
#define ROULETTE_BLINK_BIT         8
#define ROULETTE_PAIR_SIDE_LAST    0x13
#define ROULETTE_SIDE_PAIR_FRAME   2
#define ROULETTE_HALF_MARKER_DX    0x58
#define ROULETTE_RESULTS_TOP_Y     0x28
#define ROULETTE_RESULTS_ROW_H     0x24
#define ROULETTE_HALF_TOP_Y        0x10
#define ROULETTE_HALF_SPLIT_Y      0x60
#define ROULETTE_HALF_BOTTOM_Y     0xb0
#define ROULETTE_CAMERA_PRESET_BYTES 0xc
#define ROULETTE_COUNT_SCALE_STEP  0x88
#define ROULETTE_ROLL_OFF          0
#define ROULETTE_ROLL_FAST         1
#define ROULETTE_ROLL_SLOW         2
#define ROULETTE_SLOW_SPIN_TARGET  0xfffff667
#define ROULETTE_SLOWDOWN_STEP     0x28
#define ROULETTE_BRAKE_STEP        0x10
#define ROULETTE_BOUNCE_STEP       0x30
#define ROULETTE_STOP_WINDOW       DEG(15)
#define ROULETTE_STOP_EDGE         DEG(5.625)

#include "game/game_common.h"
#include "nitro/hw/io_registers.h"
#include "minigame/minigame_number.h"
#include "base_types.h"
#include "engine/math/vector_2d.h"
#include "minigame/mushroom_roulette.h"
#include "engine/model/model_simple.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"

#define ROULETTE_NUM_NUMBERS  12
#define ROULETTE_PAIR_FIRST   0xc
#define ROULETTE_PAIR_LAST    0x1c
#define ROULETTE_QUAD_FIRST   0x1d
#define ROULETTE_QUAD_LAST    0x22
#define ROULETTE_HALF_LOW     0x23
#define ROULETTE_HALF_HIGH    0x24

#define ROULETTE_PAYOUT_SINGLE 12
#define ROULETTE_PAYOUT_PAIR   6
#define ROULETTE_PAYOUT_QUAD   3
#define ROULETTE_PAYOUT_HALF   2

#define ROULETTE_NUM_STRIPS    4
#define ROULETTE_RESULT_FRAMES 120
#define ROULETTE_FPS           60
#define ROULETTE_COUNTDOWN_FRAMES 180
#define ROULETTE_COUNT_X       0x80
#define ROULETTE_COUNT_Y       0x60
#define ROULETTE_CREDITS_X     0xc
#define ROULETTE_CREDITS_Y     0xc
#define ROULETTE_TOP_SCREEN_Y_OFFSET 0x20
#define ROULETTE_SUB_PLTT_OFFSET 0x1a0
#define ROULETTE_SUB_PLTT_BYTES  0x60
#define ROULETTE_OBJ_PLTT_BYTES  0x100

#define ASSET_ROULETTE_BMD      0x021d
#define ASSET_ROULETTE_BALL_BMD 0x021e

#define RACER_MOVE       0
#define RACER_FREE       1
#define RACER_DRAGGED    2
#define RACER_PLACED     3
#define RACER_TO_PAYOUT  4
#define RACER_PAYOUT_HOP 5
#define RACER_HIDDEN     6
#define RACER_RETURN     7

#define ROULETTE_NO_TILE 37

void* d_sc_mg_roulette_c_class_init(void);
BaseSpawnInfo<void> g_profile_mg_roulette = { d_sc_mg_roulette_c_class_init, 0x17f, 0x17f };

typedef struct {
    short v[12];
} short_tbl12;

struct RouletteStrip {
    RouletteRunner* racers[5];
    s16 payout_index;
    s16 count;
};
typedef char RouletteStripSizeMustBe0x18[sizeof(RouletteStrip) == 0x18 ? 1 : -1];

#define SCENE_BONUS ((g_mg_scene != 0) \
                        ? g_mg_scene->m_credits : 0)

FxVec2 s_roulette_tiles[37] = {
    FxVec2(0x70000, 0x24000), FxVec2(0xa0000, 0x24000), FxVec2(0xd0000, 0x24000),
    FxVec2(0x70000, 0x4c000), FxVec2(0xa0000, 0x4c000), FxVec2(0xd0000, 0x4c000),
    FxVec2(0x70000, 0x74000), FxVec2(0xa0000, 0x74000), FxVec2(0xd0000, 0x74000),
    FxVec2(0x70000, 0x9c000), FxVec2(0xa0000, 0x9c000), FxVec2(0xd0000, 0x9c000),
    FxVec2(0x88000, 0x24000), FxVec2(0xb8000, 0x24000), FxVec2(0x88000, 0x4c000),
    FxVec2(0xb8000, 0x4c000), FxVec2(0x88000, 0x74000), FxVec2(0xb8000, 0x74000),
    FxVec2(0x88000, 0x9c000), FxVec2(0xb8000, 0x9c000), FxVec2(0x70000, 0x38000),
    FxVec2(0xa0000, 0x38000), FxVec2(0xd0000, 0x38000), FxVec2(0x70000, 0x60000),
    FxVec2(0xa0000, 0x60000), FxVec2(0xd0000, 0x60000), FxVec2(0x70000, 0x88000),
    FxVec2(0xa0000, 0x88000), FxVec2(0xd0000, 0x88000), FxVec2(0x88000, 0x38000),
    FxVec2(0xb8000, 0x38000), FxVec2(0x88000, 0x60000), FxVec2(0xb8000, 0x60000),
    FxVec2(0x88000, 0x88000), FxVec2(0xb8000, 0x88000), FxVec2(0x38000, 0x38000),
    FxVec2(0x38000, 0x88000),
};

extern "C" {
int get_game_language(void);
void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
void* load_file(int id);
void decompress_lz16(void* src, void* dst);
void ov004_deallocate(void* ptr);
void free_gfx_slots_by_id(int arg);

void* ov004_load_file(int id);
void mg_lose_credits(int amount);
void mg_gain_credits(int amount);
void mg_draw_number_rotated(int, int, int, int, int, int, u16);

int s_roulette_results_timer;
int s_roulette_result_index = -1;
char s_roulette_camera_preset_fov[8] = { 0x00, 0x08, 0x00, 0x08, 0x00, 0x10, 0x00, 0x00 };
RouletteStrip* s_roulette_strips[4];
void* s_roulette_landed_racer;
extern int g_global_timer;

extern const s32 s_roulette_strip_sprite_base[4] = {
    0,
    2,
    6,
    8,
};
extern OamEntry* s_roulette_strip_sprites[];
extern OamEntry** s_roulette_text_sprites_by_language[];
extern const int s_roulette_payout_multipliers[4] = {
    12,
    6,
    3,
    2,
};
extern OamEntry* s_roulette_racer_sprites;

static inline int roulette_is_single_tile(int tile)
{
    return tile <= ROULETTE_NUM_NUMBERS - 1;
}

static inline int roulette_is_pair_tile(int tile)
{
    return tile >= ROULETTE_PAIR_FIRST && tile <= ROULETTE_PAIR_LAST;
}

static inline int roulette_is_quad_tile(int tile)
{
    return tile >= ROULETTE_QUAD_FIRST && tile <= ROULETTE_QUAD_LAST;
}

extern short_tbl12 s_roulette_slow_stops;

extern const short s_roulette_stop_tiles[12] = {
    2, 9, 5, 6, 4, 8, 1, 10, 3, 11, 0, 7,
};

extern const int s_roulette_tile_bounds[7] = {
    0x38, 0x58, 0x80, 0x90, 0xb0, 0xc0, 0xe8,
};
extern const int s_roulette_row_edges_y[8] = {
    0x10, 0x30, 0x40, 0x58, 0x68, 0x80, 0x90, 0xb0,
};
extern const short s_roulette_quad_numbers[6][4] = {
    { 0, 1, 3, 4 }, { 1, 2, 4, 5 }, { 3, 4, 6, 7 }, { 4, 5, 7, 8 }, { 6, 7, 9, 10 }, { 7, 8, 10, 11 },
};
extern const short s_roulette_pair_numbers[17][2] = {
    { 0, 1 }, { 1, 2 }, { 3, 4 }, { 4, 5 }, { 6, 7 }, { 7, 8 }, { 9, 10 }, { 10, 11 }, { 0, 3 },
    { 1, 4 }, { 2, 5 }, { 3, 6 }, { 4, 7 }, { 5, 8 }, { 6, 9 }, { 7, 10 }, { 8, 11 },
};
extern s32 s_mg_coin_rise_frames;
extern u16 g_mg_coins_status;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}
int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames);
void mg_coins_start_payout(int);
void mg_coins_update(void);
void mg_coins_reset(void);
void roulette_results_draw(void);
void roulette_strip_add_racer(RouletteStrip* strip, RouletteRunner* runner);
void roulette_strip_reset(RouletteStrip* strip);
void roulette_board_update(RouletteWheel* board);
int roulette_board_load_models(RouletteWheel*);
void roulette_board_start_spin(RouletteWheel*);
void roulette_board_draw(RouletteWheel*);
void roulette_board_start_slowdown(RouletteWheel* board);
void roulette_board_set_state_spin(RouletteWheel* board);
int roulette_board_free_models(RouletteWheel* board);
short roulette_tile_at(int x, int y);
int roulette_racer_get_payout(RouletteRunner* runner, int tile);
void roulette_racer_check_landing_b(RouletteRunner* runner);
int roulette_racer_check_landing_a(RouletteRunner* runner);
void roulette_racer_update(RouletteRunner* runner);
void roulette_racer_release(RouletteRunner* runner);
void roulette_racer_draw(RouletteRunner*);
void roulette_racer_init(RouletteRunner* runner);
void roulette_racer_place_at_start(RouletteRunner* runner);
void roulette_racer_move_to_tile(RouletteRunner* runner, int tile);
void roulette_racer_set_target(RouletteRunner* runner, FxVec2* target);
void roulette_racer_set_velocity_toward(RouletteRunner* runner, FxVec2* target, int scale);
void roulette_racer_aim_at(RouletteRunner* runner, FxVec2* target);
void roulette_strip_draw_racers(RouletteStrip* strip);
void roulette_strip_draw(RouletteStrip* strip, int y);

s32 dScMgRoulette_c::init_resources()
{
    void *bg_chars, *bg_map, *file, *pltt;

    mg_set_top_screen_y_offset(ROULETTE_TOP_SCREEN_Y_OFFSET);

    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x04000
    );
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x2800,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );

    bg_chars = load_file(ASSET_D_2D_MG_BG_ROULETTE_NCG_BIN);
    bg_map = load_file(ASSET_D_2D_MG_BG_ROULETTE_NSC_BIN);
    file = load_file(ASSET_D_2D_YAKU_NSC_BIN);
    pltt = load_file(ASSET_D_2D_MG_BG_ROULETTE_NCL_BIN);
    decompress_lz16(bg_chars, G2S_GetBG2CharPtr());
    decompress_lz16(bg_map, G2S_GetBG2ScrPtr());
    decompress_lz16(file, G2S_GetBG0ScrPtr());
    GXS_LoadBGPltt(pltt, ROULETTE_SUB_PLTT_OFFSET, ROULETTE_SUB_PLTT_BYTES);
    deallocate(bg_chars);
    deallocate(bg_map);
    deallocate(file);
    deallocate(pltt);

    G2S_BG0Mosaic(0);
    G2S_BG2Mosaic(0);
    set_sub_bg0_offset(0, 0);
    set_sub_bg2_offset(0, 0);
    G2S_SetBG0Priority(ROULETTE_SUB_BG_PRIORITY);
    G2S_SetBG2Priority(ROULETTE_SUB_BG_PRIORITY);

    file = load_file(ASSET_D_2D_MG_ROULETTE_NCG_BIN);
    pltt = load_file(ASSET_D_2D_MG_ROULETTE_NCL_BIN);
    decompress_lz16(file, G2_GetOBJCharPtr());
    decompress_lz16(file, G2S_GetOBJCharPtr());
    GX_LoadOBJPltt(pltt, 0, ROULETTE_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(pltt, 0, ROULETTE_OBJ_PLTT_BYTES);
    deallocate(file);
    deallocate(pltt);

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);

    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;
    if (roulette_board_load_models(&m_board) == 0)
        return 0;

    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
    mg_place_banners_on_top_screen();
    roulette_strip_link_all((char*)m_meter);
    start_round(-1);
    return 1;
}

static inline int is_spin_stopped(const RouletteWheel& board)
{
    return board.m_spin_speed == 0;
}

s32 dScMgRoulette_c::behavior()
{
    switch (m_phase) {
        case 0:
            break;
        case 1:
            if (m_dealer.is_anim_done() != 0) {
                if (m_board.m_roll_sound == 0) {
                    m_board.m_roll_sound = 1;
                }
            }
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
            if (m_dealer.is_anim_done() != 0) {
                m_phase_timer -= 1;
                if (m_phase_timer == 0) {
                    m_camera_preset = 1;
                    if (m_deal_index < m_racer_count) {
                        FxVec2 deal_pos;
                        int deal_y;

                        deal_y = (int)(0 - (m_deal_index << 16)) + FX32_CONST(128);
                        deal_pos.x = FX32_CONST(32);
                        deal_pos.y = deal_y;
                        roulette_racer_aim_at(&m_racers[m_deal_index], &deal_pos);
                        m_deal_index += 1;
                        m_phase_timer = ROULETTE_DEAL_INTERVAL;
                        mg_lose_credits(1);
                        Audio::play_bank2_2_d(NCS_SE_MGM_COIN_AUTOBET);
                    } else {
                        for (int i = 0; i < m_racer_count; i++)
                            m_racers[i].state = RACER_FREE;
                        m_phase_timer = ROULETTE_BET_FRAMES;
                        m_dealer.play_idle();
                        m_phase += 1;
                        m_deal_index = 0;
                        Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_APP);
                    }
                }
            }
            break;
        case ROULETTE_PHASE_BET: {
            int timer = m_phase_timer;
            if (timer % ROULETTE_FPS == 0 && timer > 0 && timer <= ROULETTE_COUNTDOWN_FRAMES) {
                Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_0);
            }
            m_phase_timer -= 1;
            if (m_phase_timer == 0) {
                {
                    short tile_type;
                    for (int i = 0; i < m_racer_count; i++) {
                        m_racers[i].tile
                                = roulette_tile_at(m_racers[i].target.x >> 12, m_racers[i].target.y >> 12);
                        tile_type = m_racers[i].tile;
                        if (roulette_is_pair_tile(tile_type) || roulette_is_quad_tile(tile_type)) {
                            roulette_racer_set_velocity_toward(
                                    &m_racers[i], &s_roulette_tiles[tile_type], ROULETTE_RACER_SCALE_FAST
                            );
                        } else {
                            roulette_racer_move_to_tile(&m_racers[i], tile_type);
                        }
                    }
                }
                m_deal_index = 0;
                m_camera_preset += 1;
                m_phase += 1;
                m_board.m_braking = 1;
                m_phase_timer = 1;
                Audio::play_bank2_2_d(NCS_SE_MGM_RL_BELL);
                {
                    int sounded = 0;
                    for (int j = 0; j < m_racer_count; j++) {
                        if (m_racers[j].tile == ROULETTE_NO_TILE) {
                            roulette_racer_init(&m_racers[j]);
                            if (sounded == 0) {
                                Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_DAPP);
                                sounded = 1;
                            }
                        } else {
                            m_racers[j].state = RACER_PLACED;
                            m_target_score += 1;
                        }
                    }
                    mg_save_record_pair(m_racer_count - m_target_score + SCENE_BONUS, 0);
                }
            }
            break;
        }
        case ROULETTE_PHASE_SPIN: {
            if (is_spin_stopped(m_board)) {
                m_prompt_enabled = 0;
                short wait = m_phase_timer;
                m_phase_timer -= 1;
                if (wait == 0) {
                    int tile = m_board.m_stop_tile;
                    m_score = 0;
                    for (int j = 0; j < m_racer_count; j++) {
                        int payout = roulette_racer_get_payout(&m_racers[j], tile);
                        if (payout == ROULETTE_PAYOUT_HALF) {
                            roulette_strip_add_racer(
                                    (RouletteStrip*)m_meter[ROULETTE_STRIP_HALF], &m_racers[j]
                            );
                        } else if (payout == ROULETTE_PAYOUT_QUAD) {
                            roulette_strip_add_racer(
                                    (RouletteStrip*)m_meter[ROULETTE_STRIP_QUAD], &m_racers[j]
                            );
                        } else if (payout == ROULETTE_PAYOUT_PAIR) {
                            roulette_strip_add_racer(
                                    (RouletteStrip*)m_meter[ROULETTE_STRIP_PAIR], &m_racers[j]
                            );
                        } else if (payout == ROULETTE_PAYOUT_SINGLE) {
                            roulette_strip_add_racer(
                                    (RouletteStrip*)m_meter[ROULETTE_STRIP_SINGLE], &m_racers[j]
                            );
                        }
                        m_score += payout;
                    }
                    mg_save_record_pair(m_score + SCENE_BONUS, 0);
                    m_unused_payout = 0;
                    m_deal_index = 0;
                    m_phase_timer = ROULETTE_RESULT_DELAY;
                    m_phase += 1;
                }
            }
            break;
        }
        case ROULETTE_PHASE_RESULT: {
            m_phase_timer -= 1;
            if (m_phase_timer == 0) {
                short target = m_target_score;
                short score = m_score;
                if (score > target) {
                    m_dealer.play_win();
                    mg_set_shared_state(MG_STATE_WIN);
                } else if (score < target) {
                    m_dealer.play_lose();
                    mg_set_shared_state(MG_STATE_LOSE);
                } else {
                    mg_set_shared_state(MG_STATE_TIE);
                }
                m_camera_preset = 0;
                m_phase += 1;
            }
            break;
        }
    }

    for (int n = 0; n < m_racer_count; n++)
        roulette_racer_update(&m_racers[n]);
    for (int n = 0; n < m_racer_count; n++)
        roulette_racer_check_landing_b(&m_racers[n]);
    roulette_board_update(&m_board);
    m_dealer.refresh_frame();
    mg_coins_update();
    return 1;
}

void roulette_draw_results_thunk(dScMgRoulette_c*)
{
    roulette_results_draw();
}

s32 dScMgRoulette_c::render()
{
    draw_credits(ROULETTE_CREDITS_X, ROULETTE_CREDITS_Y, 0);
    mg_coins_draw();

    {
        int i = m_racer_count - 1;
        for (; i >= 0; i--)
            roulette_racer_draw(&m_racers[i]);
    }

    roulette_draw_results_thunk(this);

    {
        if (is_spin_stopped(m_board)) {
            if (m_phase < ROULETTE_PHASE_COINS_START) {
                if (g_global_timer & ROULETTE_BLINK_BIT) {
                    s16 idx = m_board.m_stop_tile;
                    hud_render_sprite(
                            s_roulette_stop_tile_marker_sprite,
                            s_roulette_tiles[idx].x >> 12,
                            s_roulette_tiles[idx].y >> 12,
                            -1,
                            1
                    );
                }
            }
        }
    }

    if (m_phase == ROULETTE_PHASE_BET) {
        int timer = m_phase_timer;
        if (timer <= ROULETTE_COUNTDOWN_FRAMES) {
            int frames = timer + (ROULETTE_FPS - 1);
            s16 rem = frames % ROULETTE_FPS;
            int seconds = frames / ROULETTE_FPS;
            int vol = rem * ROULETTE_COUNT_SCALE_STEP + FX32_ONE;
            if (vol > FX32_CONST(2))
                vol = FX32_CONST(2);
            mg_draw_number_rotated(ROULETTE_COUNT_X, ROULETTE_COUNT_Y, seconds, 1, -1, FX_Inv(vol), 0);
        }
    }

    {
        s16 preset = m_camera_preset;
        if (preset != 0) {
            int off = preset * ROULETTE_CAMERA_PRESET_BYTES;
            s16 angle = *(s16*)(s_roulette_camera_preset_fov + preset * 2);
            {
                int d1 = *(int*)(s_roulette_camera_preset_pos_z + off);
                int b1 = *(int*)(s_roulette_camera_preset_pos_y + off);
                int pos_x = *(int*)(s_roulette_camera_preset_pos_x + off);
                m_camera.m_pos.x = pos_x;
                m_camera.m_pos.y = b1;
                m_camera.m_pos.z = d1;
            }
            {
                int look_at_z = *(int*)(s_roulette_camera_preset_look_at_z + off);
                int e2 = *(int*)(s_roulette_camera_preset_look_at_y + off);
                int d2 = *(int*)(s_roulette_camera_preset_look_at_x + off);
                m_camera.m_look_at.x = d2;
                m_camera.m_look_at.y = e2;
                m_camera.m_look_at.z = look_at_z;
            }
            m_camera.m_fov_angle = angle;
            camera_update_matrices(&m_camera);
        } else {
            camera_init_dealer_view(&m_camera);
        }
        if (preset != 0)
            roulette_board_draw(&m_board);
        else
            m_dealer.draw_self();
    }

    return 1;
}

s32 dScMgRoulette_c::cleanup_resources()
{
    roulette_board_free_models(&m_board);
    return 1;
}

int dScMgRoulette_c::can_end_state(int)
{
    switch (m_phase) {
        case ROULETTE_PHASE_STRIPS:
            free_gfx_slots_by_id(MG_BANNER_NONE);
            if (roulette_results_tick() != 0)
                (m_phase)++;
            break;
        case ROULETTE_PHASE_DEALER_WAIT:
            if (m_dealer.is_idle() != 0) {
                m_phase_timer = ROULETTE_DEALER_DELAY;
                m_deal_index = 0;
                (m_phase)++;
            }
            break;
        case ROULETTE_PHASE_COINS_DELAY:
            (m_phase_timer)--;
            if (m_phase_timer == 0) {
                if (m_score != 0)
                    mg_coins_start_payout(m_score);
                (m_phase)++;
            }
            break;
        case ROULETTE_PHASE_COINS_START:
            (m_phase)++;
        case ROULETTE_PHASE_COINS_WAIT:
        default:
            if (g_mg_coins_status <= 1)
                return 1;
            break;
    }
    return 0;
}

void dScMgRoulette_c::start_round(int)
{
    int i;
    RouletteRunner* runner;
    int count;

    roulette_strip_reset_all();
    m_dealer.start_swap();

    m_score = 0;
    m_phase_timer = ROULETTE_START_DELAY;

    runner = m_racers;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        roulette_racer_place_at_start(runner);
        runner++;
    }

    m_deal_index = 0;
    m_target_score = 0;
    count = 0;
    if (g_mg_scene != 0)
        count = g_mg_scene->m_credits;
    if (count >= ROULETTE_MAX_RACERS)
        count = ROULETTE_MAX_RACERS;
    m_racer_count = count;

    roulette_board_start_spin(&m_board);

    s_roulette_landed_racer = 0;
    m_camera_preset = 0;
    m_unused_scale = FX32_CONST(0.0625);
    m_unused_timer = 0;
    m_unused_byte_a = 0;
    m_unused_byte_b = 0;
    m_unused_byte_c = 0;
    m_unused_byte_d = 0;
    m_unused_byte_e = 0;
    m_phase = 1;

    mg_coins_reset();
    g_mg_coins_show_delta = 1;
}

void roulette_racer_aim_at(RouletteRunner* runner, FxVec2* target)
{
    runner->home.x = target->x;
    runner->home.y = target->y;
    roulette_racer_set_velocity_toward(runner, target, ROULETTE_RACER_SCALE_SLOW);
}

void roulette_racer_set_velocity_toward(RouletteRunner* runner, FxVec2* target, int scale)
{
    FxVec2 delta;
    FxVec2 step;
    runner->target.x = target->x;
    runner->target.y = target->y;
    delta.set_diff(&runner->target, &runner->pos);
    step.set_scaled(&delta, scale);
    runner->step.x = step.x;
    runner->step.y = step.y;
    if (runner->step.x < 0)
        runner->step.x = -runner->step.x;
    if (runner->step.y < 0)
        runner->step.y = -runner->step.y;
}

void roulette_racer_set_target(RouletteRunner* runner, FxVec2* target)
{
    FxVec2 delta;
    runner->target.x = target->x;
    runner->target.y = target->y;
    delta.set_diff(&runner->target, &runner->pos);
    runner->step.x = delta.x;
    runner->step.y = delta.y;
    if (runner->step.normalize()) {
        runner->step.scale_by(FX32_CONST(24));
    }
    if (runner->step.x < 0)
        runner->step.x = -runner->step.x;
    if (runner->step.y < 0)
        runner->step.y = -runner->step.y;
}

void roulette_racer_move_to_tile(RouletteRunner* runner, int tile)
{
    FxVec2 goal;
    goal.x = runner->target.x;
    goal.y = runner->target.y;
    if ((unsigned short)(short)(tile - ROULETTE_HALF_LOW) <= 1) {
        FxVec2 centre = s_roulette_tiles[tile];
        int lo = centre.x + FX32_CONST(8);
        int hi = centre.x + FX32_CONST(24);
        if (goal.x >= lo) {
            if (goal.x <= hi)
                hi = goal.x;
            lo = hi;
        }
        goal.x = lo;
        lo = centre.y - FX32_CONST(32);
        hi = centre.y + FX32_CONST(32);
        if (goal.y >= lo) {
            if (goal.y <= hi)
                hi = goal.y;
            lo = hi;
        }
        goal.y = lo;
        roulette_racer_set_velocity_toward(runner, &goal, ROULETTE_RACER_SCALE_FAST);
        return;
    }
    if (!roulette_is_single_tile(runner->tile))
        return;
    FxVec2 centre = s_roulette_tiles[tile];
    int lo = centre.x - FX32_CONST(16);
    int hi = centre.x + FX32_CONST(16);
    if (goal.x >= lo) {
        if (goal.x <= hi)
            hi = goal.x;
        lo = hi;
    }
    goal.x = lo;
    lo = centre.y - FX32_CONST(12);
    hi = centre.y + FX32_CONST(12);
    if (goal.y >= lo) {
        if (goal.y <= hi)
            hi = goal.y;
        lo = hi;
    }
    goal.y = lo;
    roulette_racer_set_velocity_toward(runner, &goal, ROULETTE_RACER_SCALE_FAST);
}

void roulette_racer_init(RouletteRunner* runner)
{
    static FxVec2 s_roulette_racer_goal(FX32_CONST(12), FX32_CONST(12));
    roulette_racer_set_velocity_toward(runner, &s_roulette_racer_goal, ROULETTE_RACER_SCALE_SLOW);
    runner->state = RACER_RETURN;
}

void roulette_racer_place_at_start(RouletteRunner* runner)
{
    runner->pos.x = FX32_CONST(12);
    runner->pos.y = FX32_CONST(12);
    runner->target.x = runner->pos.x;
    runner->target.y = runner->pos.y;
    runner->step.x = 0;
    runner->step.y = 0;
    runner->state = RACER_HIDDEN;
    runner->tile = ROULETTE_NO_TILE;
    runner->payout = 0;
    runner->priority = 1;
}

void roulette_racer_release(RouletteRunner* runner)
{
    runner->tile = ROULETTE_NO_TILE;
    runner->state = RACER_FREE;
    roulette_racer_set_velocity_toward(runner, &runner->home, ROULETTE_RACER_SCALE_FAST);
}

void roulette_racer_update(RouletteRunner* runner)
{
    u8 state;
    s16 type;

    state = runner->state;
    if (state == RACER_MOVE || state == RACER_PLACED) {
        approach_linear(runner->pos.x, runner->target.x, runner->step.x);
        approach_linear(runner->pos.y, runner->target.y, runner->step.y);
    }

    state = runner->state;
    if (state == RACER_FREE) {
        roulette_racer_check_landing_a(runner);
        approach_linear(runner->pos.x, runner->target.x, runner->step.x);
        approach_linear(runner->pos.y, runner->target.y, runner->step.y);
    } else if (state == RACER_RETURN) {
        FxVec2 out;
        approach_linear(runner->pos.x, runner->target.x, runner->step.x);
        approach_linear(runner->pos.y, runner->target.y, runner->step.y);
        out.set_diff(&runner->target, &runner->pos);
        if (out.x != 0)
            return;
        if (out.y != 0)
            return;
        runner->state = RACER_HIDDEN;
        mg_gain_credits(1);
    } else if (state == RACER_TO_PAYOUT) {
        FxVec2 out;
        approach_linear(runner->pos.x, runner->target.x, runner->step.x);
        approach_linear(runner->pos.y, runner->target.y, runner->step.y);
        out.set_diff(&runner->target, &runner->pos);
        if (out.x != 0)
            return;
        if (out.y == 0) {
            runner->hop = ROULETTE_HOP_FRAMES;
            runner->state = RACER_PAYOUT_HOP;
        }
    } else if (state == RACER_PAYOUT_HOP) {
        s32 d;
        s32 q;
        d = s_mg_coin_rise_frames;
        q = -((runner->hop - (d >> 1)) << 12) / d - FX32_CONST(0.375);
        runner->pos.y += (s32)((((s64)q << 14) + FX32_CONST(0.5)) >> 12);
        runner->hop -= 1;
        if (runner->hop == 0)
            runner->state = RACER_HIDDEN;
    } else if (state == RACER_DRAGGED) {
        FxVec2 vec;
        u8 idx = g_active_player_slot;
        if (g_touch_info[idx].held != 0) {
            vec.x = g_touch_info[idx].x << 12;
            vec.y = g_touch_info[idx].y << 12;
            roulette_racer_set_target(runner, &vec);
        } else {
            type = roulette_tile_at(runner->target.x >> 12, runner->target.y >> 12);
            runner->tile = type;
            if (type != ROULETTE_NO_TILE) {
                type = runner->tile;
                if (roulette_is_pair_tile(type) || roulette_is_quad_tile(type))
                    roulette_racer_set_velocity_toward(
                            runner, &s_roulette_tiles[type], ROULETTE_RACER_SCALE_FAST
                    );
                else
                    roulette_racer_move_to_tile(runner, type);
                Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_DROP_OK);
            } else {
                Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_DROP_NG);
                roulette_racer_release(runner);
            }
            s_roulette_landed_racer = 0;
            runner->state = RACER_FREE;
        }
        approach_linear(runner->pos.x, runner->target.x, runner->step.x);
        approach_linear(runner->pos.y, runner->target.y, runner->step.y);
    }
}

int roulette_racer_check_landing_a(RouletteRunner* runner)
{
    int idx;
    int flag;
    int dx;
    int dy;
    if (s_roulette_landed_racer != 0) {
        return 0;
    }
    idx = g_active_player_slot;
    flag = 0;
    if (g_touch_info[idx].held) {
        if (g_touch_info[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag == 0) {
        return 0;
    }
    idx = g_active_player_slot;
    dx = (runner->pos.x >> 0xc) - g_touch_info[idx].x;
    dy = (runner->pos.y >> 0xc) - g_touch_info[idx].y;
    if ((((dx >= (-ROULETTE_GRAB_RADIUS)) && (dx < ROULETTE_GRAB_RADIUS)) && (dy >= (-ROULETTE_GRAB_RADIUS)))
        && (dy < ROULETTE_GRAB_RADIUS)) {
        Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_DRAG);
        s_roulette_landed_racer = (void*)runner;
        runner->state = RACER_DRAGGED;
        runner->grab_x = dx << 0xc;
        runner->grab_y = dy << 0xc;
        return 1;
    }
    return 0;
}

void roulette_racer_check_landing_b(RouletteRunner* runner)
{
    int idx;
    int flag;
    int dx;
    int dy;
    int px, py, touch_x, touch_y;
    s16 tile;
    if (s_roulette_landed_racer != 0)
        return;
    idx = g_active_player_slot;
    flag = 0;
    if (g_touch_info[idx].held) {
        if (g_touch_info[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag == 0)
        return;
    if (runner->state != RACER_FREE)
        return;
    idx = g_active_player_slot;
    px = runner->pos.x;
    py = runner->pos.y;
    touch_x = g_touch_info[idx].x;
    tile = runner->tile;
    px >>= 12;
    touch_y = g_touch_info[idx].y;
    py >>= 12;
    dx = px - touch_x;
    dy = py - touch_y;
    if (tile != ROULETTE_NO_TILE)
        return;
    if (roulette_tile_at(touch_x, touch_y) == ROULETTE_NO_TILE)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGM_RL_CO_DRAG);
    s_roulette_landed_racer = (void*)runner;
    runner->state = RACER_DRAGGED;
    runner->grab_x = dx << 12;
    runner->grab_y = dy << 12;
}

void roulette_racer_draw(RouletteRunner* runner)
{
    if (runner->state == RACER_HIDDEN)
        return;
    render_oam_both_screens(
            s_roulette_racer_sprites, runner->pos.x >> 0xc, runner->pos.y >> 0xc, -1, runner->priority, 0
    );
    runner->priority = 1;
}

int roulette_racer_get_payout(RouletteRunner* runner, int tile)
{
    int landed = runner->tile;
    int payout = 0;

    if (roulette_is_single_tile(landed)) {
        if (landed == tile)
            payout = ROULETTE_PAYOUT_SINGLE;
    } else if (roulette_is_pair_tile(landed)) {
        if (tile == s_roulette_pair_numbers[landed - ROULETTE_PAIR_FIRST][0]
            || tile == s_roulette_pair_numbers[landed - ROULETTE_PAIR_FIRST][1])
            payout = ROULETTE_PAYOUT_PAIR;
    } else if (roulette_is_quad_tile(landed)) {
        if (tile == s_roulette_quad_numbers[landed - ROULETTE_QUAD_FIRST][0]
            || tile == s_roulette_quad_numbers[landed - ROULETTE_QUAD_FIRST][1]
            || tile == s_roulette_quad_numbers[landed - ROULETTE_QUAD_FIRST][2]
            || tile == s_roulette_quad_numbers[landed - ROULETTE_QUAD_FIRST][3])
            payout = ROULETTE_PAYOUT_QUAD;
    } else if ((landed == ROULETTE_HALF_LOW && tile < ROULETTE_NUM_NUMBERS / 2)
               || (landed == ROULETTE_HALF_HIGH && tile >= ROULETTE_NUM_NUMBERS / 2)) {
        payout = ROULETTE_PAYOUT_HALF;
    }
    runner->payout = payout;
    return payout;
}

short roulette_tile_at(int x, int y)
{
    short tile = ROULETTE_NO_TILE;

    if (x > s_roulette_tile_bounds[0] && x <= s_roulette_tile_bounds[1]) {
        if (y > ROULETTE_HALF_TOP_Y && y <= ROULETTE_HALF_SPLIT_Y) {
            tile = ROULETTE_HALF_LOW;
        } else if (y > ROULETTE_HALF_SPLIT_Y && y <= ROULETTE_HALF_BOTTOM_Y) {
            tile = ROULETTE_HALF_HIGH;
        }
    } else if (x > s_roulette_tile_bounds[1] && x <= s_roulette_tile_bounds[2]) {
        if (y > s_roulette_row_edges_y[0] && y <= s_roulette_row_edges_y[1]) {
            tile = 0;
        } else if (y > s_roulette_row_edges_y[1] && y <= s_roulette_row_edges_y[2]) {
            tile = 0x14;
        } else if (y > s_roulette_row_edges_y[2] && y <= s_roulette_row_edges_y[3]) {
            tile = 3;
        } else if (y > s_roulette_row_edges_y[3] && y <= s_roulette_row_edges_y[4]) {
            tile = 0x17;
        } else if (y > s_roulette_row_edges_y[4] && y <= s_roulette_row_edges_y[5]) {
            tile = 6;
        } else if (y > s_roulette_row_edges_y[5] && y <= s_roulette_row_edges_y[6]) {
            tile = 0x1a;
        } else if (y > s_roulette_row_edges_y[6] && y <= s_roulette_row_edges_y[7]) {
            tile = 9;
        }
    } else if (x > s_roulette_tile_bounds[2] && x <= s_roulette_tile_bounds[3]) {
        if (y > s_roulette_row_edges_y[0] && y <= s_roulette_row_edges_y[1]) {
            tile = 0xc;
        } else if (y > s_roulette_row_edges_y[1] && y <= s_roulette_row_edges_y[2]) {
            tile = 0x1d;
        } else if (y > s_roulette_row_edges_y[2] && y <= s_roulette_row_edges_y[3]) {
            tile = 0xe;
        } else if (y > s_roulette_row_edges_y[3] && y <= s_roulette_row_edges_y[4]) {
            tile = 0x1f;
        } else if (y > s_roulette_row_edges_y[4] && y <= s_roulette_row_edges_y[5]) {
            tile = 0x10;
        } else if (y > s_roulette_row_edges_y[5] && y <= s_roulette_row_edges_y[6]) {
            tile = 0x21;
        } else if (y > s_roulette_row_edges_y[6] && y <= s_roulette_row_edges_y[7]) {
            tile = 0x12;
        }
    } else if (x > s_roulette_tile_bounds[3] && x <= s_roulette_tile_bounds[4]) {
        if (y > s_roulette_row_edges_y[0] && y <= s_roulette_row_edges_y[1]) {
            tile = 1;
        } else if (y > s_roulette_row_edges_y[1] && y <= s_roulette_row_edges_y[2]) {
            tile = 0x15;
        } else if (y > s_roulette_row_edges_y[2] && y <= s_roulette_row_edges_y[3]) {
            tile = 4;
        } else if (y > s_roulette_row_edges_y[3] && y <= s_roulette_row_edges_y[4]) {
            tile = 0x18;
        } else if (y > s_roulette_row_edges_y[4] && y <= s_roulette_row_edges_y[5]) {
            tile = 7;
        } else if (y > s_roulette_row_edges_y[5] && y <= s_roulette_row_edges_y[6]) {
            tile = 0x1b;
        } else if (y > s_roulette_row_edges_y[6] && y <= s_roulette_row_edges_y[7]) {
            tile = 0xa;
        }
    } else if (x > s_roulette_tile_bounds[4] && x <= s_roulette_tile_bounds[5]) {
        if (y > s_roulette_row_edges_y[0] && y <= s_roulette_row_edges_y[1]) {
            tile = 0xd;
        } else if (y > s_roulette_row_edges_y[1] && y <= s_roulette_row_edges_y[2]) {
            tile = 0x1e;
        } else if (y > s_roulette_row_edges_y[2] && y <= s_roulette_row_edges_y[3]) {
            tile = 0xf;
        } else if (y > s_roulette_row_edges_y[3] && y <= s_roulette_row_edges_y[4]) {
            tile = 0x20;
        } else if (y > s_roulette_row_edges_y[4] && y <= s_roulette_row_edges_y[5]) {
            tile = 0x11;
        } else if (y > s_roulette_row_edges_y[5] && y <= s_roulette_row_edges_y[6]) {
            tile = 0x22;
        } else if (y > s_roulette_row_edges_y[6] && y <= s_roulette_row_edges_y[7]) {
            tile = 0x13;
        }
    } else if (x > s_roulette_tile_bounds[5] && x <= s_roulette_tile_bounds[6]) {
        if (y > s_roulette_row_edges_y[0] && y <= s_roulette_row_edges_y[1]) {
            tile = 2;
        } else if (y > s_roulette_row_edges_y[1] && y <= s_roulette_row_edges_y[2]) {
            tile = 0x16;
        } else if (y > s_roulette_row_edges_y[2] && y <= s_roulette_row_edges_y[3]) {
            tile = 5;
        } else if (y > s_roulette_row_edges_y[3] && y <= s_roulette_row_edges_y[4]) {
            tile = 0x19;
        } else if (y > s_roulette_row_edges_y[4] && y <= s_roulette_row_edges_y[5]) {
            tile = 8;
        } else if (y > s_roulette_row_edges_y[5] && y <= s_roulette_row_edges_y[6]) {
            tile = 0x1c;
        } else if (y > s_roulette_row_edges_y[6] && y <= s_roulette_row_edges_y[7]) {
            tile = 0xb;
        }
    }
    return tile;
}

int roulette_board_load_models(RouletteWheel* board)
{
    board->m_wheel_file = (BMDFile*)ov004_load_file(ASSET_ROULETTE_BMD);
    board->m_ball_file = (BMDFile*)ov004_load_file(ASSET_ROULETTE_BALL_BMD);
    dExtSimpleModel_c::update_file_offsets(*board->m_wheel_file);
    dExtSimpleModel_c::update_file_offsets(*board->m_ball_file);
    if (board->m_wheel.set_file(board->m_wheel_file, 1, -1) == 0)
        return 0;
    if (board->m_ball.set_file(board->m_ball_file, 1, -1) == 0)
        return 0;
    board->m_roll_sound = 0;
    board->m_roll_sound_handle = 0;
    return 1;
}

int roulette_board_free_models(RouletteWheel* res)
{
    if (res->m_wheel_file)
        ov004_deallocate(res->m_wheel_file);
    if (res->m_ball_file)
        ov004_deallocate(res->m_ball_file);
    return 1;
}

void roulette_board_start_spin(RouletteWheel* board)
{
    board->m_ball_radius = FX32_CONST(4.125);
    board->m_ball_radius_vel = 0;
    board->m_orbit_angle = 0;
    board->m_board_angle = 0;
    board->m_angle_step = DEG(5.625);
    board->m_board_spin = -DEG(2.8125);
    board->m_spin_speed = RAND_FX() + FX32_CONST(2.0);
    board->m_braking = 0;
    roulette_board_set_state_spin(board);
}

void roulette_board_set_state_spin(RouletteWheel* board)
{
    board->m_state = &RouletteWheel::state_spin;
}

void RouletteWheel::state_spin()
{
    int spin = m_spin_speed;
    int pull = FX_Div(FX_MUL(spin, spin), m_ball_radius) - FX32_CONST(0.75);

    spin = m_spin_speed;
    int scaled = FX_MUL(spin, FX32_CONST(0.3125));
    int step = FX_Div(scaled, m_ball_radius);
    m_angle_step = (s16)step;

    m_orbit_angle += m_angle_step;

    m_ball_radius_vel = (int)(((s64)m_ball_radius_vel * FX32_CONST(0.9921875) + FX32_CONST(0.5)) >> 12);

    m_ball_radius_vel += pull;
    m_ball_radius += m_ball_radius_vel;

    int radius = m_ball_radius;
    if (radius > FX32_CONST(4.125)) {
        radius = FX32_CONST(4.125);
        m_ball_radius = radius;
        m_ball_radius_vel = 0;
    } else if (radius < FX32_CONST(2.75)) {
        approach_linear(m_spin_speed, ROULETTE_SLOW_SPIN_TARGET, ROULETTE_SLOWDOWN_STEP);
        roulette_board_start_slowdown(this);
    } else {
        if (m_roll_sound == ROULETTE_ROLL_FAST) {
            m_roll_sound_handle = 0;
            m_roll_sound = ROULETTE_ROLL_SLOW;
        }
    }

    if (m_braking != 0) {
        approach_linear(m_spin_speed, 0, ROULETTE_BRAKE_STEP);
    }

    u16 angle = m_orbit_angle;
    int dist = m_ball_radius;
    int idx = angle >> 4;
    s16 cos_value = FX_CosIdx(idx);
    s16 sin_value = FX_SinIdx(idx);

    FxVec3 ball_pos;
    ball_pos.x = FX_MUL(dist, cos_value);
    ball_pos.y = FX_MUL(dist, FX32_CONST(0.25)) + FX32_CONST(0.46875);
    ball_pos.z = FX_MUL(dist, sin_value);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, ball_pos.x, ball_pos.y, ball_pos.z);

    m_ball.mat4x3 = g_scratch_mtx;
}

void roulette_board_start_slowdown(RouletteWheel* board)
{
    board->m_spin_speed += FX32_CONST(0.078125);
    board->m_slow_bias = -board->m_board_angle;
    board->m_state = &RouletteWheel::state_slow;
}

void RouletteWheel::state_slow()
{
    int spin_abs;
    int pull;
    short sum;
    short_tbl12 stops;
    short difference;
    short idx;
    int extra;
    int angidx;
    short t0, t1;
    int x, y, z;
    FxVec3 ball_pos;

    spin_abs = m_spin_speed - FX32_CONST(0.078125);
    if (spin_abs < 0)
        spin_abs = -spin_abs;
    pull = FX_Div(FX_MUL(spin_abs, spin_abs), m_ball_radius) - FX32_CONST(0.75);

    m_angle_step = FX_Div(FX_MUL(m_spin_speed, FX32_CONST(0.3125)), m_ball_radius);

    m_orbit_angle += m_angle_step;

    m_ball_radius_vel = FX_MUL(m_ball_radius_vel, FX32_CONST(0.375));
    m_ball_radius_vel += pull;
    m_ball_radius += m_ball_radius_vel;

    if (m_ball_radius > FX32_CONST(2.75)) {
        m_ball_radius = FX32_CONST(2.75);
        m_ball_radius_vel = 0;
    } else if (m_ball_radius < FX32_CONST(1.375)) {
        m_ball_radius = FX32_CONST(1.375);
        m_ball_radius_vel = 0;
    }

    sum = m_orbit_angle + m_slow_bias;

    stops = s_roulette_slow_stops;

    for (idx = 0; idx < ROULETTE_NUM_NUMBERS; idx++) {
        short ad;
        difference = sum - stops.v[idx];
        ad = difference < 0 ? (short)(-difference) : difference;
        if (ad < ROULETTE_STOP_WINDOW)
            break;
    }

    m_stop_tile = s_roulette_stop_tiles[idx];

    extra = 0;
    if (m_ball_radius < FX32_CONST(2)) {
        if (difference < -ROULETTE_STOP_EDGE && (difference - m_angle_step) >= -ROULETTE_STOP_EDGE) {
            m_orbit_angle = (stops.v[idx] - ROULETTE_STOP_EDGE) - m_slow_bias;
            m_spin_speed = -FX_MUL(m_spin_speed, FX32_CONST(0.9375));
            approach_linear(m_spin_speed, ROULETTE_SLOW_SPIN_TARGET, ROULETTE_BOUNCE_STEP);
            if (m_roll_sound != 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_RL_STOP);
                m_roll_sound = 0;
            }
        } else if (difference > ROULETTE_STOP_EDGE && (difference - m_angle_step) <= ROULETTE_STOP_EDGE) {
            m_orbit_angle = (stops.v[idx] + ROULETTE_STOP_EDGE) - m_slow_bias;
            m_spin_speed = -FX_MUL(m_spin_speed, FX32_CONST(0.875));
            if (m_roll_sound != 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_RL_STOP);
                m_roll_sound = 0;
            }
        } else {
            if (difference < 0)
                difference = -difference;
            if (difference > ROULETTE_STOP_EDGE) {
                m_ball_radius = FX32_CONST(2);
                m_ball_radius_vel = 0;
            }
        }
        extra = FX_MUL(m_ball_radius - FX32_CONST(2), FX32_CONST(0.0625));
    }

    approach_linear(m_spin_speed, 0, ROULETTE_BOUNCE_STEP);

    angidx = ((unsigned short)(sum + m_board_angle)) >> 4;
    t0 = FX_CosIdx(angidx);
    t1 = FX_SinIdx(angidx);

    x = FX_MUL(m_ball_radius, t0);
    y = FX_MUL(m_ball_radius, FX32_CONST(0.25)) + FX32_CONST(0.46875) + extra;
    z = FX_MUL(m_ball_radius, t1);
    ball_pos.x = x;
    ball_pos.y = y;
    ball_pos.z = z;
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, ball_pos.x, ball_pos.y, ball_pos.z);

    m_ball.mat4x3 = g_scratch_mtx;
}

void roulette_board_update(RouletteWheel* c)
{
    c->m_board_angle += c->m_board_spin;
    c->m_wheel.data.bones[2].rot_x = -c->m_board_angle;
    c->m_wheel.update_verts();
    matrix4_x3_from_translation(&g_scratch_mtx, 0, 0, 0);
    c->m_wheel.mat4x3 = g_scratch_mtx;
    (c->*(c->m_state))();
    {
        short s = c->m_roll_sound;
        if (s == 0)
            return;
        if (s == ROULETTE_ROLL_SLOW)
            c->m_roll_sound_handle = sound_play_if_not_active(
                    c->m_roll_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_RL_ROLL_LOW, 0
            );
        else
            c->m_roll_sound_handle = sound_play_if_not_active(
                    c->m_roll_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_RL_ROLL, 0
            );
    }
}

void roulette_board_draw(RouletteWheel* board)
{
    board->m_wheel.render(0);
    board->m_ball.render(0);
}

void roulette_strip_reset(RouletteStrip* strip)
{
    int i;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++)
        strip->racers[i] = 0;
    strip->payout_index = ROULETTE_NUM_STRIPS;
    strip->count = 0;
}

void roulette_strip_add_racer(RouletteStrip* strip, RouletteRunner* runner)
{
    int i;
    strip->count += 1;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        if (strip->racers[i] == 0) {
            strip->racers[i] = runner;
            return;
        }
    }
}

void roulette_strip_draw(RouletteStrip* strip, int y)
{
    int idx = get_game_language();
    OamEntry* p = s_roulette_text_sprites_by_language[idx][ROULETTE_STRIP_TEXT_SPRITE];
    hud_render_sprite(p, ROULETTE_STRIP_LABEL_X, y, -1, -1);

    mg_draw_big_number(
            ROULETTE_STRIP_MULT_X,
            y,
            s_roulette_payout_multipliers[strip->payout_index],
            0,
            -1,
            MG_BIGNUM_START,
            0
    );

    {
        int b = y + ROULETTE_STRIP_ROW_DY;
        render_oam_both_screens(s_roulette_racer_sprites, ROULETTE_STRIP_RACER_X, b, -1, 1, 0);
        mg_draw_big_number(ROULETTE_STRIP_COUNT_X, b, strip->count, 0, -1, MG_BIGNUM_END, 0);
    }
}

void roulette_strip_draw_racers(RouletteStrip* strip)
{
    int i;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        RouletteRunner* runner = strip->racers[i];
        int tile, frame, payout_index, x, y;
        if (runner == 0)
            return;
        runner->priority = 0;
        payout_index = strip->payout_index;
        tile = runner->tile;
        frame = s_roulette_strip_sprite_base[payout_index];
        if (g_global_timer & ROULETTE_BLINK_BIT)
            frame++;
        if (tile >= ROULETTE_PAIR_FIRST && tile <= ROULETTE_PAIR_SIDE_LAST)
            frame += ROULETTE_SIDE_PAIR_FRAME;
        x = s_roulette_tiles[tile].x >> 12;
        y = s_roulette_tiles[tile].y >> 12;
        if (payout_index == ROULETTE_STRIP_HALF)
            x += ROULETTE_HALF_MARKER_DX;
        hud_render_sprite(s_roulette_strip_sprites[frame], x, y, -1, -1);
    }
}

void roulette_strip_link_all(char* p)
{
    int i;
    for (i = 0; i < ROULETTE_NUM_STRIPS; i++) {
        s_roulette_strips[i] = (RouletteStrip*)p;
        p += sizeof(RouletteStrip);
    }
}

void roulette_strip_reset_all(void)
{
    int i;
    for (i = 0; i < ROULETTE_NUM_STRIPS; i++) {
        roulette_strip_reset(s_roulette_strips[i]);
        s_roulette_strips[i]->payout_index = (short)i;
    }
    s_roulette_result_index = -1;
    s_roulette_results_timer = 0;
}

int roulette_results_tick(void)
{
    if (approach_linear(s_roulette_results_timer, 0, 1) != 0) {
        int idx;
        s_roulette_result_index = s_roulette_result_index + 1;
        idx = s_roulette_result_index;
        s_roulette_results_timer = ROULETTE_RESULT_FRAMES;
        while (idx < ROULETTE_NUM_STRIPS) {
            if (s_roulette_strips[idx]->count != 0)
                break;
            s_roulette_result_index = s_roulette_result_index + 1;
            idx = s_roulette_result_index;
        }
        if (idx < ROULETTE_NUM_STRIPS) {
            sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
        }
    }
    return s_roulette_result_index >= ROULETTE_NUM_STRIPS;
}

void roulette_results_draw(void)
{
    int n = s_roulette_result_index;
    int y;
    int i;
    if (n < 0)
        return;
    n = n + 1;
    if (n > ROULETTE_NUM_STRIPS)
        n = ROULETTE_NUM_STRIPS;
    y = ROULETTE_RESULTS_TOP_Y;
    for (i = 0; i < n; i++) {
        RouletteStrip* strip = s_roulette_strips[i];
        if (strip->count > 0) {
            roulette_strip_draw(strip, y);
            y += ROULETTE_RESULTS_ROW_H;
        }
    }
    if (s_roulette_result_index >= ROULETTE_NUM_STRIPS)
        return;
    roulette_strip_draw_racers(s_roulette_strips[s_roulette_result_index]);
}

RouletteRunner::~RouletteRunner()
{ }
