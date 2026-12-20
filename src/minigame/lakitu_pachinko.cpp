#define PACHINKO_HIT_RADIUS         0x18
#define PACHINKO_HIT_NEAR           0x10
#define PACHINKO_HIT_PAUSE_FRAMES   0x20
#define PACHINKO_FX_KIND_B          2
#define PACHINKO_FX_FRAME_TICKS     6
#define PACHINKO_FX_LAST_FRAME_A    3
#define PACHINKO_FX_LAST_FRAME_B    5
#define PACHINKO_FX_TARGET_LEAD     2
#define PACHINKO_BALL_POP_FRAMES    16
#define PACHINKO_FLYER_TRACKS       4
#define PACHINKO_FLYER_SLOW_RIGHT_X 0xc0
#define PACHINKO_FLYER_TURN_RIGHT_X 0xf0
#define PACHINKO_FLYER_SLOW_LEFT_X  0x40
#define PACHINKO_FLYER_TURN_LEFT_X  0x10
#define PACHINKO_FLYER_PAUSE_RAND   8
#define PACHINKO_FLYER_PAUSE_MIN    16
#define PACHINKO_FLYER_DESCEND_END  0xc0
#define PACHINKO_FLYER_PASSES_RAND  3
#define PACHINKO_FLYER_PASSES_MIN   2
#define PACHINKO_FLYER_DELAY_RAND   32
#define PACHINKO_FLYER_DELAY_MIN    512
#define PACHINKO_PIPE_TICKS         4
#define PACHINKO_PIPE_START_FRAMES  3
#define PACHINKO_PIPE_LOOP_FRAMES   6
#define PACHINKO_PIPE_IDLE_FRAMES   8
#define PACHINKO_PIPE_IDLE_LAPS     2
#define PACHINKO_SPRITE_PRIORITY    2
#define PACHINKO_SUB_BG3_PRIORITY   2
#define PACHINKO_DECO_ROWS          PACHINKO_NUM_ROWS
#define PACHINKO_SCORE_DIGITS       6
#define PACHINKO_BG_SINK_Y          0x40
#define PACHINKO_BG_SCROLL_END_X    (-0x90)
#define PACHINKO_BG_WAIT_FRAMES     600
#define PACHINKO_BALL_SIDE_BASE     FX32_CONST(0.375)
#define PACHINKO_BALL_SIDE_PER_LEVEL_SHIFT 7
#define PACHINKO_BALL_FALL_BASE     FX32_CONST(0.25)
#define PACHINKO_BALL_FALL_PER_LEVEL FX32_CONST(0.0390625)
#define PACHINKO_BALL_FALL_HIGH_BASE FX32_CONST(0.71875)
#define PACHINKO_BALL_LIMIT_BASE    FX32_CONST(0.375)
#define PACHINKO_BALL_LIMIT_HIGH    FX32_CONST(0.84375)
#define PACHINKO_BALL_FALL_RAND     8
#define PACHINKO_BALL_ACCEL_PER_LEVEL 4
#define PACHINKO_BALL_ACCEL_BASE    8
#define PACHINKO_BALL_WALL_RIGHT    0xf0
#define PACHINKO_BALL_WALL_LEFT     0x10
#define PACHINKO_BALL_DRIFT_ACCEL   FX32_CONST(0.0078125)
#define PACHINKO_DRIFT_RIGHT        1
#define PACHINKO_DRIFT_LEFT         2
#define PACHINKO_DRIFT_TIMER_RAND   32
#define PACHINKO_DRIFT_TIMER_MIN    32
#define PACHINKO_DRIFT_RETURN_MIN   16
#define PACHINKO_DRIFT_PAUSE_RAND   16
#define PACHINKO_GLIDE_NUM          9
#define PACHINKO_GLIDE_DEN          10
#define PACHINKO_FALL_TRACKS        6
#define PACHINKO_FALL_PITCH_RANGE   0x180
#define PACHINKO_FALL_PITCH_CENTRE  0x80
#define PACHINKO_WAVE_COLUMNS       5
#define PACHINKO_WAVE_JITTER_STEPS  4
#define PACHINKO_WAVE_JITTER_PX     8

#pragma defer_codegen off

#include "base_types.h"
#include "game/player/player_controls.h"
#include "nitro/hw/io_registers.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "minigame/lakitu_pachinko.h"
#include "game/actor/spawn_params.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "minigame/minigame_banner_ids.h"

#define PACHINKO_NUM_ROWS      3
#define PACHINKO_NUM_TARGETS   4
#define PACHINKO_NUM_PIPES     2
#define PACHINKO_NUM_POPUPS    30
#define PACHINKO_MAX_LEVEL     9998
#define PACHINKO_MAX_COMBO     5
#define PACHINKO_BALL_STRIDE   0x38
#define PACHINKO_SHOT_STRIDE   0x38

#define PACHINKO_COIN_FLIP() PACHINKO_RAND(2)
#define PACHINKO_RAND_MASK    0x7fff

#define PACHINKO_POPUP_FRAMES       48
#define PACHINKO_END_DELAY          64
#define PACHINKO_SHOT_FRAMES        64
#define PACHINKO_FIRST_BALL_DELAY   16
#define PACHINKO_FIRST_WAVE_DELAY   96
#define PACHINKO_WAVE_START_DELAY   80
#define PACHINKO_MIN_WAVE_DELAY     32
#define PACHINKO_PROMPT_HIDE_SCORE  3000

#define PACHINKO_SPAWNS_PER_LEVEL   10
#define PACHINKO_WAVE_LEVEL_LIMIT   0x28
#define PACHINKO_WAVE_SLOT_ROWS     16
#define PACHINKO_WAVE_LEVEL_CAP     4
#define PACHINKO_WAVE_LEVEL_BOOST   0xc
#define PACHINKO_ANGLE_STEPS        12
#define PACHINKO_DOWN_ANGLE         0xc000
#define PACHINKO_WAVE_BALL_SPEED    0xe80
#define PACHINKO_SHOT_BALL_SPEED    0x2000
#define PACHINKO_ROTATION_LIMIT     0x1800
#define PACHINKO_ROW_TILT           0x1000
#define PACHINKO_ROUND_HALF         0x800

#define PACHINKO_LAUNCH_X       0x80
#define PACHINKO_LAUNCH_Y       0x20
#define PACHINKO_LAUNCH_RADIUS  6
#define PACHINKO_DRAG_MAX_X     0xf8
#define PACHINKO_DRAG_MIN_X     8
#define PACHINKO_DRAG_MAX_Y     0xb8
#define PACHINKO_DRAG_MIN_Y     8
#define PACHINKO_PULL_FAST_DELTA 10
#define PACHINKO_MIN_PULL       0x10
#define PACHINKO_STRONG_PULL    0x40
#define PACHINKO_MAX_SHOT_SPEED 0xa000
#define PACHINKO_GRAVITY_STEP   0x10
#define PACHINKO_INITIAL_PREV_DIST 4
#define PACHINKO_OFFSCREEN_TOP_Y    0x120
#define PACHINKO_OFFSCREEN_BOTTOM_Y 0xd0
#define PACHINKO_OFFSCREEN_RIGHT_X  0x140
#define PACHINKO_OFFSCREEN_LEFT_X   0x40
#define PACHINKO_FLYER_MAX_X        0x120
#define PACHINKO_FLYER_MIN_X        0x20
#define PACHINKO_FLYER_EXIT_RIGHT_X 0x110
#define PACHINKO_FLYER_EXIT_LEFT_X  0x10
#define PACHINKO_BALL_MAX_X         0x130
#define PACHINKO_BALL_MIN_X         0x30
#define PACHINKO_BALL_MAX_Y         0xf0
#define PACHINKO_BALL_MIN_Y         0x110
#define PACHINKO_BALL_TOP_Y         0xf2

#define PACHINKO_BG2_BYTES          0x6000
#define PACHINKO_TILE_PIXEL_MASK    7
#define PACHINKO_PLOT_DOT_SIZE      2
#define PACHINKO_AIM_SEGMENTS       2
#define AIM_LEFT_PIVOT_X            0x6c
#define AIM_RIGHT_PIVOT_X           0x94
#define AIM_PIVOT_Y                 0x22
#define AIM_LINE_OFFSET             4
#define AIM_LINE_COLOR              2

#define PACHINKO_BG_PLTT_OFFSET     0x60
#define PACHINKO_BG_PLTT_BYTES      0x1a0
#define PACHINKO_SCREEN_BYTES       0x800
#define PACHINKO_OBJ_PLTT_BYTES     0x100
#define PACHINKO_BG2_FILL           0x3073
#define PACHINKO_BG2_FILL_BYTES     0x1000
#define PACHINKO_SCREEN_ROWS        24
#define PACHINKO_SCREEN_COLS        32
#define PACHINKO_TOP_SCREEN_Y_OFFSET 0x20

#define PACHINKO_SETUP   0
#define PACHINKO_PLAY    1
#define PACHINKO_RESULTS 2

#define ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN        0x0005
#define ASSET_D_2D_KOOPA_SHIP_UP_NSC_BIN       0x0006
#define ASSET_D_2D_MG_BG_KOOPA_SHIP_UP_NCG_BIN 0x0046

#define BG_WAITING  0
#define BG_RISE_IN  1
#define BG_SCROLL   2
#define BG_SINK_OUT 3

#define FLYER_WAITING 0
#define FLYER_DESCEND 1
#define FLYER_CROSS   2
#define FLYER_PAUSE   3
#define FLYER_LEAVE   4

#define PIPE_PICK 0
#define PIPE_RISE 1
#define PIPE_SINK 2
#define PIPE_IDLE 3

#define BALL_WAITING   0
#define BALL_FALL      1
#define BALL_DRIFT     2
#define BALL_DIVE      3
#define BALL_GLIDE     4
#define BALL_SPIN_AWAY 5
#define BALL_POP       6

#define BOBOMB_WAIT_GRAB 0
#define BOBOMB_AIM       1
#define BOBOMB_FLYING    2
#define BOBOMB_FALL_AWAY 3
#define BOBOMB_REMOVE    4

#define ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN 0x005c
#define ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN 0x005d
#define ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN 0x005e
#define ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN   0x005f
#define ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN   0x0060
#define ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN   0x0061
#define ASSET_D_2D_MG_PACHINKO_NCG_BIN         0x00e0
#define ASSET_D_2D_MG_PACHINKO_NCL_BIN         0x00e1

typedef void (dScMgPachinko_c::*PMF)(int);

struct OamEntry;

#include "engine/math/matrix_2d.h"

#define SHOT_BASE ((int)&((dScMgPachinko_c *)0)->m_shot)
#define SHOT_OFF(member) (SHOT_BASE + (int)&((DScMgPachinkoShot *)0)->member)

#define PACHINKO_RAND(n) (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n)) >> 15)

namespace CoreLib {
s16 atan2(s32, s32);
int sqrt(unsigned long long val);
}

namespace Audio {
void play_bank2_2_d(unsigned int id);
}

extern "C" {
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern int mg_get_submitted_score(void);
extern void mg_draw_top_right_counter(int value, int digits);
extern int mg_get_top_record(void);
extern void mg_draw_top_left_counter(int score);
extern void mg_submit_score(int self);
extern void set_bg2_offset(int a, int b);
struct OamEntry;
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
extern void mg_render_sprite_both_pal_mtx(OamEntry* sprite, int x, int y, int a3, Mat2x2* m);
extern int mg_render_sprite_both_scaled(
        OamEntry* attr, int x, int y, int palette, int priority, int scale, int rotation
);
extern void mg_set_shared_state(int state);
extern void mg_set_top_screen_y_offset(int a);
extern void play_bank2_at_screen_x(int a, int b);
extern void free_gfx_slots_by_id(int arg);
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);
extern void deallocate(void* p);

extern void GX_LoadBG3Scr(void* dst, u32 offset, u32 len);

extern unsigned char g_main_screen_layers;
extern u8 g_sub_screen_layers;

extern OamEntry* s_pachinko_deco_sprite;
extern const unsigned char s_pachinko_pipe_rise_start_frames[4] = { 4, 5, 6, 0 };
extern const unsigned char s_pachinko_pipe_sink_start_frames[4] = { 6, 5, 4, 0 };
extern const unsigned char s_pachinko_pipe_rise_frames[8] = { 0, 1, 2, 3, 2, 1, 0, 0 };
extern const unsigned char s_pachinko_pipe_sink_frames[8] = { 7, 8, 9, 10, 9, 8, 0, 0 };
extern const int s_pachinko_pipe_start_x[2] = { 0x38, 0xc8 };
extern const int s_pachinko_pipe_kinds[2] = { 1, 2 };
extern const u8 s_pachinko_pipe_idle_frames[8] = { 11, 12, 13, 14, 15, 14, 13, 12 };
extern const u8 s_pachinko_pipe_idle_times[8] = { 4, 2, 3, 2, 4, 2, 3, 2 };
extern const s32 s_pachinko_deco_row_x[3] = { 0x30, 0x70, 0xb0 };
extern const int s_pachinko_pipe_rise_stops[4] = { 0x10, 0x94, 0x20, 0xa4 };
extern const s32 s_pachinko_pipe_sink_stops[4] = { 0x6c, 0xf0, 0x5c, 0xe0 };
extern const int s_pachinko_target_x[4] = { 0x38, 0x68, 0x98, 0xc8 };
extern OamEntry* s_pachinko_fx_sprites_a[];
extern OamEntry* s_pachinko_fx_sprites_b[];
extern OamEntry* s_pachinko_pipe_sprites[];
extern OamEntry* s_pachinko_target_sprites[];
extern OamEntry* s_pachinko_flyer_sprites[];
extern const int s_pachinko_wave_column_x[5] = { 0x18, 0x50, 0x80, 0xb0, 0xe0 };
extern const int s_pachinko_pop_sfx[6] = { 383, 384, 385, 386, 387, 387 };
extern OamEntry* s_pachinko_ball_sprites[];
extern OamEntry* s_pachinko_bob_omb_sprites;
extern u16 s_pachinko_pop_scores[];
extern u8 s_pachinko_wave_slots[];

extern PMF s_pachinko_bg_state_table[];
extern PMF s_pachinko_pipe_state_table[];
extern PMF s_pachinko_bob_omb_state_table[];
extern PMF s_pachinko_flyer_state_table[];
extern PMF s_pachinko_ball_state_table[];
}
extern int screen_x_to_pan(int a);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);
extern void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);
extern int sound_play_if_not_active(int handle, int player, int id, short unused);

dScMgPachinko_c::~dScMgPachinko_c()
{ }

void dScMgPachinko_c::deco_draw_all()
{
    for (int i = 0; i < PACHINKO_DECO_ROWS; i++) {
        if (m_row[i].visible != 0) {
            g_oam::render(
                    false,
                    s_pachinko_deco_sprite,
                    m_row[i].x >> 12,
                    m_row[i].y >> 12,
                    -1,
                    -1,
                    FX32_CONST(1),
                    FX32_CONST(1),
                    m_row[i].angle,
                    -1
            );
        }
    }
}

void dScMgPachinko_c::deco_update_all()
{
    int i;

    for (i = 0; i < PACHINKO_NUM_ROWS; i++) {
        m_row[i].x = (s_pachinko_deco_row_x[i] << 12) - m_bg[0].x;
        m_row[i].y = -m_bg[0].y;
        if (m_row[i].dir != 0) {
            m_row[i].angle -= DEG(0.3515625);
            if ((s16)m_row[i].angle <= -PACHINKO_ROW_TILT) {
                m_row[i].angle = -DEG(22.5);
                m_row[i].dir = 0;
            }
        } else {
            m_row[i].angle += DEG(0.3515625);
            if ((s16)m_row[i].angle >= PACHINKO_ROW_TILT) {
                m_row[i].angle = DEG(22.5);
                m_row[i].dir++;
            }
        }
    }
}

void dScMgPachinko_c::deco_show_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_ROWS; i++) {
        if (m_row[i].active == 0) {
            m_row[i].active = 1;
            m_row[i].visible = 1;
            m_row[i].x = (s_pachinko_deco_row_x[i] << 12) - m_bg[0].x;
            m_row[i].y = -m_bg[0].y;
            m_row[i].unused_angle_step = 0;
            m_row[i].angle = 0;
            m_row[i].dir = 0;
        }
    }
}

void dScMgPachinko_c::deco_hide_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_ROWS; i++) {
        m_row[i].active = 0;
        m_row[i].visible = 0;
    }
}

void dScMgPachinko_c::bg_state_sink_out(int i)
{
    int y;
    m_bg[i].x += m_bg[i].vx;
    m_bg[i].y += m_bg[i].vy;
    if (m_bg[i].vx <= -FX32_ONE)
        m_bg[i].vx += FX32_CONST(0.015625);
    if (m_bg[i].vy >= FX32_CONST(3))
        m_bg[i].vy += FX32_CONST(0.0625);
    y = m_bg[i].y >> 12;
    set_bg2_offset(m_bg[i].x >> 12, y);
    if (y < PACHINKO_BG_SINK_Y)
        return;
    m_bg[i].timer = PACHINKO_BG_WAIT_FRAMES;
    m_bg[i].state = BG_WAITING;
    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
    deco_hide_all();
}

void dScMgPachinko_c::bg_state_scroll(int i)
{
    int x;

    m_bg[i].x += m_bg[i].vx;
    if (m_bg[i].vx <= -FX32_CONST(2))
        m_bg[i].vx -= FX32_CONST(0.0625);

    x = m_bg[i].x >> 12;
    set_bg2_offset(x, m_bg[i].y >> 12);

    if (x > PACHINKO_BG_SCROLL_END_X)
        return;

    m_bg[i].vy = FX32_CONST(0.5);
    m_bg[i].state = BG_SINK_OUT;
}

void dScMgPachinko_c::bg_state_rise_in(int i)
{
    int y;
    int x;

    m_bg[i].x += m_bg[i].vx;
    m_bg[i].y += m_bg[i].vy;
    if (m_bg[i].vx <= -FX32_CONST(2))
        m_bg[i].vx -= FX32_CONST(0.0625);
    if (m_bg[i].vy <= -FX32_CONST(0.75))
        m_bg[i].vy += FX32_CONST(0.015625);
    x = m_bg[i].x >> 12;
    y = m_bg[i].y >> 12;
    if (y <= 0) {
        y = 0;
        m_bg[i].y = 0;
        m_bg[i].vy = 0;
        m_bg[i].state = BG_SCROLL;
    }
    set_bg2_offset(x, y);
}

void dScMgPachinko_c::bg_state_waiting(int idx)
{
    int x, y;

    if (m_phase == PACHINKO_RESULTS)
        return;
    if (m_bg[idx].timer != 0) {
        m_bg[idx].timer--;
        return;
    }
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    m_bg[idx].x = FX32_CONST(256);
    m_bg[idx].y = FX32_CONST(64);
    m_bg[idx].vx = -FX32_ONE;
    m_bg[idx].vy = -FX32_ONE;
    x = m_bg[idx].x >> 12;
    y = m_bg[idx].y >> 12;
    m_bg[idx].state = BG_RISE_IN;
    G2_SetBG2Offset(x, y);
    deco_show_all();
}

void dScMgPachinko_c::bg_update()
{
    if (m_bg[0].active) {
        (this->*s_pachinko_bg_state_table[m_bg[0].state])(0);
    }
    deco_update_all();
}

void dScMgPachinko_c::bg_start()
{
    m_bg[0].active = 1;
    m_bg[0].x = FX32_CONST(256);
    m_bg[0].y = FX32_CONST(64);
    m_bg[0].vx = 0;
    m_bg[0].vy = 0;
    m_bg[0].state = BG_WAITING;
    m_bg[0].timer = 0;
    G2_SetBG2Offset(m_bg[0].x >> 12, m_bg[0].y >> 12);
}

void dScMgPachinko_c::bg_stop()
{
    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
    m_bg[0].active = 0;
}

void dScMgPachinko_c::target_draw_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        if (m_target[i].visible != 0) {
            mg_render_sprite_both(
                    s_pachinko_target_sprites[m_target[i].sprite],
                    m_target[i].x >> 0xc,
                    m_target[i].y >> 0xc,
                    -1,
                    1
            );
        }
    }
}

void dScMgPachinko_c::target_show_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        m_target[i].active = 1;
        m_target[i].visible = 1;
        m_target[i].x = s_pachinko_target_x[i] << 12;
        m_target[i].y = FX32_CONST(160);
        m_target[i].sprite = 0;
    }
}

void dScMgPachinko_c::target_hide_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        m_target[i].active = 0;
        m_target[i].visible = 0;
    }
}

void dScMgPachinko_c::flyer_draw()
{
    if (m_flyer[0].visible == 0)
        return;
    int x = m_flyer[0].x;
    int y = m_flyer[0].y;
    mg_render_sprite_both(s_pachinko_flyer_sprites[m_flyer[0].facing], x >> 0xc, y >> 0xc, -1, -1);
}

void dScMgPachinko_c::flyer_check_hits(int idx)
{
    int i;
    int j;
    int delta_x;
    int delta_y;
    u8 state;

    if (m_flyer[idx].state == FLYER_WAITING)
        return;

    for (i = 0; i < SHOT_NUM; i++) {
        if (m_shot[i].active == 0)
            continue;
        if (m_shot[i].state < BOBOMB_FLYING)
            continue;
        delta_x = (m_flyer[idx].x - m_shot[i].x) >> 12;
        delta_y = (m_flyer[idx].y - m_shot[i].y) >> 12;
        if (CoreLib::sqrt(delta_x * delta_x + delta_y * delta_y) > PACHINKO_HIT_RADIUS)
            continue;

        m_hit_pause = PACHINKO_HIT_PAUSE_FRAMES;
        m_shot[i].active = 0;
        m_shot[i].visible = 0;
        fx_spawn(m_flyer[idx].x, m_flyer[idx].y, PACHINKO_FX_KIND_B, 0, 0);
        for (j = 0; j < BALL_NUM; j++) {
            if (m_ball[j].active == 0)
                continue;
            state = m_ball[j].state;
            if (state == BALL_WAITING)
                continue;
            if (state < BALL_SPIN_AWAY) {
                m_ball[j].state = BALL_POP;
                m_ball[j].timer = PACHINKO_BALL_POP_FRAMES;
            }
        }
        m_flyer[idx].visible = 0;
        m_flyer[idx].active = 0;
        m_flyer_out = 0;
        Audio::play_bank2_2_d(NCS_SE_MGM_JUGEM_DEAD);
        return;
    }
}

void dScMgPachinko_c::flyer_state_leave(int i)
{
    m_flyer[i].sound = sound_keep_looping_with_track_params(
            m_flyer[i].sound,
            NCS_SEQARC_SYSTEM,
            NCS_SE_MGM_JUGEM_MOVE,
            PACHINKO_FLYER_TRACKS,
            0,
            0,
            screen_x_to_pan(m_flyer[i].x),
            0
    );
    m_flyer[i].x += m_flyer[i].vx;
    if ((m_flyer[i].x >> 12) >= PACHINKO_FLYER_EXIT_RIGHT_X
        || (m_flyer[i].x >> 12) <= -PACHINKO_FLYER_EXIT_LEFT_X) {
        m_flyer[i].active = 0;
        m_flyer[i].visible = 0;
        m_flyer_out = 0;
    }
}

void dScMgPachinko_c::flyer_state_pause(int i)
{
    if (m_flyer[i].delay != 0) {
        m_flyer[i].delay--;
        if ((s16)m_flyer[i].delay < 0)
            m_flyer[i].delay = 0;
        return;
    }
    m_flyer[i].state = FLYER_CROSS;
    m_flyer[i].passes--;
}

void dScMgPachinko_c::flyer_state_cross(int i)
{
    int x;
    u8 flag;
    m_flyer[i].sound = sound_keep_looping_with_track_params(
            m_flyer[i].sound,
            NCS_SEQARC_SYSTEM,
            NCS_SE_MGM_JUGEM_MOVE,
            PACHINKO_FLYER_TRACKS,
            0,
            0,
            screen_x_to_pan(m_flyer[i].x),
            0
    );
    m_flyer[i].x += m_flyer[i].vx;
    flag = m_flyer[i].facing;
    x = m_flyer[i].x >> 12;
    if (flag != 0) {
        if (x >= PACHINKO_FLYER_SLOW_RIGHT_X)
            m_flyer[i].vx -= FX32_CONST(0.03125);
        else if (m_flyer[i].vx <= FX32_CONST(3))
            m_flyer[i].vx += FX32_CONST(0.125);
        if (x >= PACHINKO_FLYER_TURN_RIGHT_X) {
            if (m_flyer[i].passes == 0) {
                m_flyer[i].state = FLYER_LEAVE;
                return;
            }
            m_flyer[i].x = FX32_CONST(240);
            m_flyer[i].vx = 0;
            m_flyer[i].facing ^= 1;
            m_flyer[i].delay = PACHINKO_RAND(PACHINKO_FLYER_PAUSE_RAND) * 2 + PACHINKO_FLYER_PAUSE_MIN;
            m_flyer[i].state = FLYER_PAUSE;
            return;
        }
    } else {
        if (x <= PACHINKO_FLYER_SLOW_LEFT_X)
            m_flyer[i].vx += FX32_CONST(0.03125);
        else if (m_flyer[i].vx >= -FX32_CONST(3))
            m_flyer[i].vx -= FX32_CONST(0.125);
        if (x <= PACHINKO_FLYER_TURN_LEFT_X) {
            if (m_flyer[i].passes == 0) {
                m_flyer[i].state = FLYER_LEAVE;
                return;
            }
            m_flyer[i].x = FX32_CONST(16);
            m_flyer[i].vx = 0;
            m_flyer[i].facing ^= 1;
            m_flyer[i].delay = PACHINKO_RAND(PACHINKO_FLYER_PAUSE_RAND) * 2 + PACHINKO_FLYER_PAUSE_MIN;
            m_flyer[i].state = FLYER_PAUSE;
            return;
        }
    }
}

void dScMgPachinko_c::flyer_state_descend(int i)
{
    m_flyer[i].y += m_flyer[i].vy;
    if (m_flyer[i].y >> 12 >= -PACHINKO_FLYER_DESCEND_END) {
        m_flyer[i].y = -FX32_CONST(192);
        m_flyer[i].vy = 0;
    } else {
        m_flyer[i].vy -= FX32_CONST(0.0234375);
    }
    flyer_state_cross(i);
}

void dScMgPachinko_c::flyer_state_waiting(int idx)
{
    unsigned int side;
    if (m_flyer[idx].delay != 0) {
        m_flyer[idx].delay--;
        if ((s16)m_flyer[idx].delay < 0)
            m_flyer[idx].delay = 0;
        return;
    }
    Audio::play_bank2_2_d(NCS_SE_MGM_JUGEM_APPEAR);
    m_flyer[idx].state = FLYER_DESCEND;
    side = PACHINKO_COIN_FLIP();
    m_flyer[idx].facing = side;
    if (side != 0) {
        m_flyer[idx].visible = 1;
        m_flyer[idx].x = -FX32_CONST(16);
        m_flyer[idx].vx = FX32_CONST(0.25);
    } else {
        m_flyer[idx].visible = 1;
        m_flyer[idx].x = FX32_CONST(272);
        m_flyer[idx].vx = -FX32_CONST(0.25);
    }
    m_flyer[idx].y = -FX32_CONST(248);
    m_flyer[idx].passes = PACHINKO_RAND(PACHINKO_FLYER_PASSES_RAND) + PACHINKO_FLYER_PASSES_MIN;
    m_flyer[idx].vy = FX32_CONST(2);
}

void dScMgPachinko_c::flyer_update()
{
    if (m_flyer[0].active == 0)
        return;
    (this->*s_pachinko_flyer_state_table[m_flyer[0].state])(0);
    flyer_check_hits(0);
}

void dScMgPachinko_c::target_choose()
{
    int targets;
    int i;
    if (m_flyer_out != 0) {
        return;
    }
    m_flyer[0].active = 1;
    m_flyer[0].state = FLYER_WAITING;
    m_flyer[0].sound = 0;
    m_flyer[0].delay = (PACHINKO_RAND(PACHINKO_FLYER_DELAY_RAND) << 3) + PACHINKO_FLYER_DELAY_MIN;
    targets = 0;
    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        if (m_target[i].active != 0) {
            targets++;
        }
    }

    if (targets == 1) {
        m_flyer[0].delay = (PACHINKO_RAND(PACHINKO_FLYER_DELAY_RAND) << 2) + PACHINKO_FLYER_DELAY_MIN;
    }
    m_flyer_out++;
}

void dScMgPachinko_c::fx_draw_all()
{
    int i;
    for (i = 0; i < FX_NUM; i++) {
        if (m_fx[i].visible) {
            int type = m_fx[i].kind;
            int x = m_fx[i].x >> 12;
            int y = m_fx[i].y >> 12;
            int idx = m_fx[i].frame;
            if (type != PACHINKO_FX_KIND_B) {
                mg_render_sprite_both(s_pachinko_fx_sprites_a[idx], x, y, -1, -1);
            } else {
                mg_render_sprite_both(s_pachinko_fx_sprites_b[idx], x, y, -1, -1);
            }
        }
    }
}

void dScMgPachinko_c::fx_update_all()
{
    int i;
    int last_frame;
    u8 target;

    for (i = 0; i < FX_NUM; i++) {
        if (m_fx[i].active == 0)
            continue;
        m_fx[i].timer++;
        if (m_fx[i].timer < PACHINKO_FX_FRAME_TICKS)
            continue;
        m_fx[i].timer = 0;
        m_fx[i].frame++;
        last_frame = PACHINKO_FX_LAST_FRAME_A;
        if (m_fx[i].kind == PACHINKO_FX_KIND_B)
            last_frame = PACHINKO_FX_LAST_FRAME_B;
        target = m_fx[i].target;
        if (target != 0 && last_frame - PACHINKO_FX_TARGET_LEAD == m_fx[i].frame) {
            m_target[target - 1].active = 0;
            m_target[target - 1].sprite = 1;
        }
        if (m_fx[i].frame >= last_frame) {
            m_fx[i].visible = 0;
            m_fx[i].active = 0;
            if (m_fx[i].points != 0)
                popup_spawn_score(i, m_fx[i].points);
        }
    }
}

void dScMgPachinko_c::fx_spawn(int x, int y, int kind, int points, int target)
{
    int i;
    for (i = 0; i < FX_NUM; i++) {
        if (m_fx[i].active == 0) {
            m_fx[i].x = x;
            m_fx[i].y = y;
            m_fx[i].active = 1;
            m_fx[i].visible = 1;
            m_fx[i].timer = 0;
            m_fx[i].frame = 0;
            m_fx[i].kind = kind;
            m_fx[i].points = points;
            m_fx[i].target = target;
            return;
        }
    }
}

void dScMgPachinko_c::check_targets_left()
{
    volatile unsigned short zero;
    int count = 0;
    int i;
    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        if (m_target[i].active != 0) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    m_phase = PACHINKO_RESULTS;
    m_end_timer = PACHINKO_END_DELAY;
    {
        unsigned chars = (unsigned)G2S_GetBG2CharPtr();
        zero = 0;
        MI_CpuFill16((void*)chars, zero, PACHINKO_BG2_BYTES);
    }
    m_unused5_c30 = 0;
    bob_omb_clear_all();
    pipe_set_all(1);
}

void dScMgPachinko_c::draw_score()
{
    mg_draw_top_right_counter(mg_get_submitted_score(), PACHINKO_SCORE_DIGITS);
}

void dScMgPachinko_c::draw_top_record()
{
    mg_draw_top_left_counter(mg_get_top_record());
}

void dScMgPachinko_c::popup_draw_all()
{
    int i;
    for (i = 0; i < POPUP_NUM; i++) {
        if (m_popup[i].timer != 0)
            mg_draw_big_number(m_popup[i].x >> 12, m_popup[i].y >> 12, m_popup[i].points, -1, -1, 0, 0);
    }
}

void dScMgPachinko_c::popup_update_all()
{
    int i;
    for (i = 0; i < POPUP_NUM; i++) {
        if (m_popup[i].timer != 0) {
            m_popup[i].timer--;
            if ((s16)m_popup[i].timer < 0)
                m_popup[i].timer = 0;
        }
    }
}

void dScMgPachinko_c::popup_spawn_score(int idx, unsigned short points)
{
    int i;
    for (i = PACHINKO_NUM_POPUPS - 1; i >= 0; i--) {
        if (m_popup[i].timer != 0)
            continue;
        m_popup[i].x = m_fx[idx].x;
        m_popup[i].y = m_fx[idx].y;
        m_popup[i].timer = PACHINKO_POPUP_FRAMES;
        m_popup[i].points = points;
        mg_submit_score(m_popup[i].points + mg_get_submitted_score());
        if ((unsigned int)mg_get_submitted_score() < PACHINKO_PROMPT_HIDE_SCORE)
            return;
        if (m_prompt_enabled != 0)
            m_prompt_enabled = 0;
        return;
    }
}

void dScMgPachinko_c::clear_aim_line()
{
    volatile unsigned short zero;
    int shot_no = m_aim_shot;
    int delta_x, delta_y;

    if (shot_no == 0)
        return;

    delta_x = PACHINKO_LAUNCH_X - (m_shot[shot_no - 1].x >> 12);
    delta_y = PACHINKO_LAUNCH_Y - (m_shot[shot_no - 1].y >> 12);

    if (delta_x < -PACHINKO_LAUNCH_RADIUS)
        return;
    if (delta_x > PACHINKO_LAUNCH_RADIUS)
        return;
    if (delta_y < -PACHINKO_LAUNCH_RADIUS)
        return;
    if (delta_y > PACHINKO_LAUNCH_RADIUS)
        return;
    if (m_shot[shot_no - 1].state != BOBOMB_FLYING)
        return;

    m_aim_shot = 0;
    {
        char* dst = (char*)G2S_GetBG2CharPtr();
        zero = 0;
        MI_CpuFill16(dst, zero, PACHINKO_BG2_BYTES);
    }
}

#pragma push

#pragma opt_loop_invariants off

void dScMgPachinko_c::plot_sub_bg2_pixels(int x, int y, int colour)
{
    int i, j, py, line, tile_y, line_ofs, row_tile, xb, x0;
    u32* bp;
    x0 = x;
    for (i = 0; i < PACHINKO_PLOT_DOT_SIZE; i++) {
        py = y - 1 + i;
        line = py & PACHINKO_TILE_PIXEL_MASK;
        tile_y = py >> 3;
        line_ofs = line * 4;
        for (j = 0; j < PACHINKO_PLOT_DOT_SIZE; j++) {
            row_tile = tile_y * 32;
            xb = x0 - 1;
            x = xb + j;
            bp = (u32*)G2S_GetBG2CharPtr();
            *(u32*)((char*)(bp + (row_tile + (x >> 3)) * 8) + line_ofs) |= colour
                    << ((x & PACHINKO_TILE_PIXEL_MASK) * 4);
        }
    }
}
#pragma pop

void dScMgPachinko_c::draw_aim_line()
{
    int i;
    int idx;
    int tx;
    int ty;
    int cx;
    int cy;
    int delta_x;
    int adx;
    int delta_y;
    int ady;
    volatile u16 fill;

    if (m_aim_shot == 0)
        return;
    idx = m_aim_shot - 1;
    if (m_shot[idx].x != m_shot[idx].prev_x || m_shot[idx].y != m_shot[idx].prev_y) {
        char* buf = (char*)G2S_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(buf, fill, PACHINKO_BG2_BYTES);
        for (i = 0; i < PACHINKO_AIM_SEGMENTS; i++) {
            if (i == 0) {
                cx = AIM_LEFT_PIVOT_X;
                tx = m_shot[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = m_shot[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx -= AIM_LINE_OFFSET;
            } else {
                cx = AIM_RIGHT_PIVOT_X;
                tx = m_shot[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = m_shot[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx += AIM_LINE_OFFSET;
            }
            delta_x = tx - cx;
            adx = delta_x;
            if (delta_x < 0)
                adx = -delta_x;
            delta_y = ty - cy;
            ady = delta_y;
            if (delta_y < 0)
                ady = -delta_y;
            if (adx >= ady) {
                m_line_err = adx / 2;
                for (;;) {
                    if (delta_x == 0) {
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (delta_x > 0) {
                        cx++;
                        m_line_err += ady;
                        if (m_line_err > adx) {
                            if (delta_y >= 0)
                                cy++;
                            else
                                cy--;
                            m_line_err -= adx;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    } else {
                        cx--;
                        m_line_err += ady;
                        if (m_line_err > adx) {
                            if (delta_y >= 0)
                                cy++;
                            else
                                cy--;
                            m_line_err -= adx;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    }
                }
            } else {
                m_line_err = ady / 2;
                for (;;) {
                    if (delta_y == 0) {
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (delta_y > 0) {
                        cy++;
                        m_line_err += adx;
                        if (m_line_err > ady) {
                            if (delta_x >= 0)
                                cx++;
                            else
                                cx--;
                            m_line_err -= ady;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy == ty)
                            break;
                    } else {
                        cy--;
                        m_line_err += adx;
                        if (m_line_err > ady) {
                            if (delta_x >= 0)
                                cx++;
                            else
                                cx--;
                            m_line_err -= ady;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy == ty)
                            break;
                    }
                }
            }
        }
    }
    m_shot[idx].prev_x = m_shot[idx].x;
    m_shot[idx].prev_y = m_shot[idx].y;
}

void dScMgPachinko_c::pipe_draw_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_PIPES; i++) {
        if (m_pipe[i].visible != 0)
            mg_render_sprite_both(
                    s_pachinko_pipe_sprites[m_pipe[i].sprite],
                    m_pipe[i].x >> 12,
                    m_pipe[i].y >> 12,
                    -1,
                    PACHINKO_SPRITE_PRIORITY
            );
    }
}

void dScMgPachinko_c::pipe_set_all(int phase)
{
    int i;
    for (i = 0; i < PACHINKO_NUM_PIPES; i++) {
        if (m_pipe[i].active) {
            m_pipe[i].state = PIPE_IDLE;
            m_pipe[i].laps = 0;
            m_pipe[i].phase = phase;
        }
    }
}

void dScMgPachinko_c::pipe_state_idle(int idx)
{
    u16* counter = &m_pipe[idx].timer;
    u8* frame = &m_pipe[idx].frame;
    u16 c = *counter;
    *counter = c + 1;
    u8 old_frame = *frame;
    if (*counter >= s_pachinko_pipe_idle_times[old_frame]) {
        *counter = 0;
        *frame = *frame + 1;
        if (*frame >= PACHINKO_PIPE_IDLE_FRAMES) {
            *frame = 0;
            m_pipe[idx].laps = m_pipe[idx].laps + 1;
        }
        m_pipe[idx].sprite = s_pachinko_pipe_idle_frames[*frame];
    }
    if (m_pipe[idx].phase != 0) {
        m_pipe[idx].laps = 0;
        return;
    }
    if (m_pipe[idx].laps >= PACHINKO_PIPE_IDLE_LAPS) {
        m_pipe[idx].state = PIPE_PICK;
        m_pipe[idx].laps = 0;
    }
}

void dScMgPachinko_c::pipe_state_sink(int i)
{
    int x;

    if (m_pipe[i].phase != 0) {
        m_pipe[i].timer++;
        if (m_pipe[i].timer < PACHINKO_PIPE_TICKS)
            return;
        m_pipe[i].timer = 0;
        m_pipe[i].frame++;
        if (m_pipe[i].frame >= PACHINKO_PIPE_START_FRAMES) {
            m_pipe[i].frame = 0;
            m_pipe[i].state = PIPE_RISE;
            m_pipe[i].phase = 0;
            return;
        }
        m_pipe[i].sprite = s_pachinko_pipe_sink_start_frames[m_pipe[i].frame];
        return;
    }

    m_pipe[i].timer++;
    if (m_pipe[i].timer >= PACHINKO_PIPE_TICKS) {
        m_pipe[i].timer = 0;
        m_pipe[i].frame++;
        if (m_pipe[i].frame >= PACHINKO_PIPE_LOOP_FRAMES)
            m_pipe[i].frame = 0;
        m_pipe[i].sprite = s_pachinko_pipe_sink_frames[m_pipe[i].frame];
    }

    m_pipe[i].x += m_pipe[i].vel;
    x = m_pipe[i].x >> 12;
    if (x >= s_pachinko_pipe_sink_stops[i + PACHINKO_NUM_PIPES]) {
        if (m_pipe[i].vel >= FX32_CONST(0.5))
            m_pipe[i].vel -= FX32_CONST(0.03125);
    } else {
        m_pipe[i].vel += FX32_CONST(0.03125);
    }
    if (x < s_pachinko_pipe_sink_stops[i])
        return;

    m_pipe[i].x = s_pachinko_pipe_sink_stops[i] << 12;
    m_pipe[i].vel = -FX32_CONST(1.0);
    m_pipe[i].phase++;
    m_pipe[i].timer = 0;
    m_pipe[i].frame = 0;
    m_pipe[i].sprite = s_pachinko_pipe_sink_start_frames[0];
}

void dScMgPachinko_c::pipe_state_rise(int i)
{
    int x;

    if (m_pipe[i].phase != 0) {
        (m_pipe[i].timer)++;
        if (m_pipe[i].timer < PACHINKO_PIPE_TICKS) {
            return;
        }
        m_pipe[i].timer = 0;
        (m_pipe[i].frame)++;
        if (m_pipe[i].frame >= PACHINKO_PIPE_START_FRAMES) {
            m_pipe[i].frame = 0;
            m_pipe[i].state = PIPE_SINK;
            m_pipe[i].phase = 0;
            return;
        }
        m_pipe[i].sprite = s_pachinko_pipe_rise_start_frames[m_pipe[i].frame];
        return;
    }

    (m_pipe[i].timer)++;
    if (m_pipe[i].timer >= PACHINKO_PIPE_TICKS) {
        m_pipe[i].timer = 0;
        (m_pipe[i].frame)++;
        if (m_pipe[i].frame >= PACHINKO_PIPE_LOOP_FRAMES) {
            m_pipe[i].frame = 0;
        }
        m_pipe[i].sprite = s_pachinko_pipe_rise_frames[m_pipe[i].frame];
    }

    m_pipe[i].x = m_pipe[i].x + m_pipe[i].vel;
    x = m_pipe[i].x >> 0xc;
    if (x <= s_pachinko_pipe_rise_stops[i + PACHINKO_NUM_PIPES]) {
        if (m_pipe[i].vel <= -FX32_CONST(0.5)) {
            m_pipe[i].vel = m_pipe[i].vel + FX32_CONST(0.03125);
        }
    } else {
        m_pipe[i].vel = m_pipe[i].vel - FX32_CONST(0.03125);
    }

    if (x > s_pachinko_pipe_rise_stops[i]) {
        return;
    }
    m_pipe[i].x = s_pachinko_pipe_rise_stops[i] << 0xc;
    m_pipe[i].vel = FX32_CONST(1.0);
    (m_pipe[i].phase)++;
    m_pipe[i].timer = 0;
    m_pipe[i].frame = 0;
    m_pipe[i].sprite = s_pachinko_pipe_rise_start_frames[0];
}

void dScMgPachinko_c::pipe_state_pick(int n)
{
    u32 rnd = random_int_internal(&g_minigame_rng.value);
    int kind = s_pachinko_pipe_kinds[(((rnd >> 16) & PACHINKO_RAND_MASK) * 2) >> 15];
    m_pipe[n].state = kind;
    m_pipe[n].phase = 0;
    if (m_pipe[n].state == PIPE_SINK) {
        m_pipe[n].sinking = 1;
        m_pipe[n].vel = FX32_CONST(1.0);
    } else {
        m_pipe[n].sinking = 0;
        m_pipe[n].vel = -FX32_CONST(1.0);
    }
    m_pipe[n].timer = 0;
    m_pipe[n].frame = 0;
    m_pipe[n].visible = 1;
}

void dScMgPachinko_c::pipe_update_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_PIPES; i++) {
        if (m_pipe[i].active != 0) {
            (this->*s_pachinko_pipe_state_table[m_pipe[i].state])(i);
        }
    }
}

void dScMgPachinko_c::pipe_reset_all()
{
    int i;
    for (i = 0; i < PACHINKO_NUM_PIPES; i++) {
        m_pipe[i].active = 1;
        m_pipe[i].visible = 0;
        m_pipe[i].state = PIPE_PICK;
        m_pipe[i].phase = 0;
        m_pipe[i].sprite = 0;
        m_pipe[i].timer = 0;
        m_pipe[i].x = s_pachinko_pipe_start_x[i] << 12;
        m_pipe[i].y = FX32_CONST(104);
        m_pipe[i].vel = 0;
        m_pipe[i].vel_y = 0;
        m_pipe[i].sinking = 0;
        m_pipe[i].laps = 0;
    }
}

#pragma push

#pragma opt_prelinearize off
static inline int FX_Mul(int v1, int v2)
{
    s64 t = (s64)v1 * v2;
    return (int)((t + PACHINKO_ROUND_HALF) >> 12);
}

void dScMgPachinko_c::ball_draw_all()
{
    int i;
    for (i = 0; i < BALL_NUM; i++) {
        if (m_ball[i].visible != 0) {
            int scale = m_ball[i].scale;
            int sprite = m_ball[i].sprite;
            Mat2x2 m;
            int cosv = FX_Mul(FX_CosIdx(m_ball[i].rotation >> 4), scale);
            int sinv = FX_Mul(FX_SinIdx(m_ball[i].rotation >> 4), scale);
            int x = (m_ball[i].x + m_ball[i].off_x) >> 12;
            int y = (m_ball[i].y + m_ball[i].off_y) >> 12;
            m.m00 = cosv;
            m.m01 = sinv;
            m.m10 = -sinv;
            m.m11 = cosv;
            mg_render_sprite_both_pal_mtx(s_pachinko_ball_sprites[sprite], x, y, -1, &m);
        }
    }
}
#pragma pop

void dScMgPachinko_c::ball_count_nearby(int i)
{
    int x, y, cnt;

    if (m_ball[i].state == BALL_SPIN_AWAY)
        return;
    x = m_ball[i].x >> 12;
    y = m_ball[i].y >> 12;
    cnt = 0;
    if (y >= PACHINKO_OFFSCREEN_BOTTOM_Y)
        cnt++;
    if (x >= PACHINKO_FLYER_MAX_X || x <= -PACHINKO_FLYER_MIN_X)
        cnt++;
    if (cnt != 0) {
        m_ball[i].active = 0;
        m_ball[i].visible = 0;
    }
}

void dScMgPachinko_c::ball_check_pipes(int idx)
{
    int i;
    int delta_x;
    int delta_y;

    if (m_ball[idx].state == BALL_SPIN_AWAY)
        return;

    for (i = 0; i < PACHINKO_NUM_TARGETS; i++) {
        if (m_target[i].active == 0)
            continue;

        delta_x = (m_target[i].x - m_ball[idx].x) >> 12;
        delta_y = (m_target[i].y - m_ball[idx].y) >> 12;
        if (delta_x < -PACHINKO_HIT_NEAR || delta_x > PACHINKO_HIT_RADIUS || delta_y < -PACHINKO_HIT_NEAR
            || delta_y > PACHINKO_HIT_RADIUS)
            continue;

        m_ball[idx].active = 0;
        m_ball[idx].visible = 0;
        fx_spawn(m_target[i].x, m_target[i].y, PACHINKO_FX_KIND_B, 0, i + 1);
        pipe_set_all(0);
        play_bank2_at_screen_x(NCS_SE_MGM_KINO_DEAD, m_ball[idx].x);
        return;
    }
}

#pragma push

#pragma opt_common_subs off

void dScMgPachinko_c::ball_aim_at_target(int i)
{
    int idx;
    int n;
    int factor;
    int dist;
    int* p_y;
    int* p_vx;
    int* p_vy;
    char* ang_base;
    s16 angle;
    int count = 0, j;
    for (j = 0; j < PACHINKO_NUM_TARGETS; j++) {
        if (m_target[j].active != 0) {
            count++;
            break;
        }
    }
    if (!count)
        return;
    n = i * PACHINKO_BALL_STRIDE;
    {
        p_y = &m_ball[i].y;
        int y = *p_y;
        if ((y >> 12) < 0)
            return;
    }
    {
        s32* vel_x_base = &m_ball[i].vel_x;
        s32* vel_y_base = &m_ball[i].vel_y;
        int a = *vel_x_base;
        s64 distSq = (s64)a * a;
        int b = *vel_y_base;
        p_vx = vel_x_base;
        distSq += (s64)b * b;
        p_vy = vel_y_base;
        dist = CoreLib::sqrt((u64)distSq);
    }
    factor = dist * PACHINKO_GLIDE_NUM / PACHINKO_GLIDE_DEN;
    idx = PACHINKO_RAND(PACHINKO_NUM_TARGETS);
    for (;;) {
        if (m_target[idx].active != 0)
            break;
        idx = PACHINKO_RAND(PACHINKO_NUM_TARGETS);
    }
    {
        DScMgPachinkoBall* ball = (DScMgPachinkoBall*)((char*)m_ball + n);
        s32* x_base = &ball->x;
        int target_y = m_target[idx].y;
        int yval = *p_y;
        int target_x = m_target[idx].x;
        int ent_x = *x_base;
        ang_base = (char*)&m_ball[0].angle;
        angle = CoreLib::atan2((target_y - yval) >> 12, (target_x - ent_x) >> 12);
        *(u16*)(ang_base + n) = angle;
        u16 ang_u = *(u16*)(ang_base + n);
        {
            fx16 cosv = FX_CosIdx(ang_u >> 4);
            *p_vx = FX_MUL(cosv, factor);
        }
        {
            u16 ang_u2 = *(u16*)(ang_base + n);
            fx16 sinv = FX_SinIdx(ang_u2 >> 4);
            *p_vy = FX_MUL(sinv, factor);
        }
        int field_byte = ((DScMgPachinkoBall*)((char*)m_ball + n))->level;
        int div40 = (field_byte * PACHINKO_FALL_PITCH_RANGE) / PACHINKO_WAVE_LEVEL_LIMIT;
        int e8ret = screen_x_to_pan(*x_base);
        play_bank2_with_track_params(
                NCS_SE_MGM_BOMB_FALL, PACHINKO_FALL_TRACKS, 0, div40 - PACHINKO_FALL_PITCH_CENTRE, e8ret
        );
        ((DScMgPachinkoBall*)((char*)m_ball + n))->state = BALL_GLIDE;
        ((DScMgPachinkoBall*)((char*)m_ball + n))->target = (u8)idx;
    }
}
#pragma pop

void dScMgPachinko_c::ball_check_fall(int idx)
{
    if (m_ball[idx].fall_played != 0)
        return;
    if ((m_ball[idx].y >> 0xc) < -PACHINKO_BALL_TOP_Y)
        return;
    m_ball[idx].fall_played++;
    play_bank2_at_screen_x(NCS_SE_MGM_BOMB_APPEAR, m_ball[idx].x);
}

void dScMgPachinko_c::ball_state_pop(int i)
{
    if (m_ball[i].timer != 0) {
        m_ball[i].timer--;
        if (m_ball[i].timer != 0)
            return;
        fx_spawn(m_ball[i].x, m_ball[i].y, PACHINKO_FX_KIND_B, s_pachinko_pop_scores[0], 0);
        play_bank2_at_screen_x(NCS_SE_MGM_BAKUHATSU, m_ball[i].x);
        return;
    }
    m_ball[i].active = 0;
    m_ball[i].visible = 0;
}

void dScMgPachinko_c::ball_state_spin_away(int i)
{
    int n = i * PACHINKO_BALL_STRIDE;
    int x;
    int y;
    int f;

    m_ball[i].x += m_ball[i].vel_x;
    m_ball[i].y += m_ball[i].vel_y;
    m_ball[i].rotation += DEG(11.25);
    if (m_ball[i].spin_radius <= FX32_CONST(48)) {
        m_ball[i].spin_radius += FX32_CONST(0.5);
    }
    {
        fx16 c = FX_CosIdx(m_ball[i].rotation >> 4);
        m_ball[i].off_x = FX_MUL(c, m_ball[i].spin_radius);
    }
    {
        fx16 s = FX_SinIdx(m_ball[i].rotation >> 4);
        m_ball[i].off_y = FX_MUL(s, m_ball[i].spin_radius);
    }

    x = (m_ball[i].x + m_ball[i].off_x) >> 12;
    y = (m_ball[i].y + m_ball[i].off_y) >> 12;
    m_ball[i].sound = sound_play_if_not_active(m_ball[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_BOMB_AWAY, 0);
    f = 0;
    if (x >= PACHINKO_BALL_MAX_X || x <= -PACHINKO_BALL_MIN_X) {
        f++;
    }
    if (y >= PACHINKO_BALL_MAX_Y || y <= -PACHINKO_BALL_MIN_Y) {
        f++;
    }
    if (f != 0) {
        m_ball[i].active = 0;
        m_ball[i].visible = 0;
    }
}

void dScMgPachinko_c::ball_state_glide(int idx)
{
    u16 target;

    m_ball[idx].x += m_ball[idx].vel_x;
    m_ball[idx].y += m_ball[idx].vel_y;
    target = m_ball[idx].angle - DEG(90);
    if ((s16)m_ball[idx].rotation > (s16)target) {
        m_ball[idx].rotation -= DEG(1.40625);
        if ((s16)m_ball[idx].rotation <= (s16)target)
            m_ball[idx].rotation = target;
    } else if ((s16)m_ball[idx].rotation < (s16)target) {
        m_ball[idx].rotation += DEG(1.40625);
        if ((s16)m_ball[idx].rotation >= (s16)target)
            m_ball[idx].rotation = target;
    }
    ball_check_hit_by_bob_omb(idx);
    ball_check_pipes(idx);
    ball_count_nearby(idx);
}

void dScMgPachinko_c::ball_state_dive(int i)
{
    unsigned short t;
    int lim;

    if (m_ball[i].timer != 0) {
        (m_ball[i].timer)--;
        if (m_ball[i].timer == 0) {
            play_bank2_at_screen_x(NCS_SE_MGM_BOMB_APPEAR2, m_ball[i].x);
        }
    }

    m_ball[i].x += m_ball[i].vel_x;
    m_ball[i].y += m_ball[i].vel_y;

    t = m_wave_level;
    if (t > PACHINKO_WAVE_LEVEL_BOOST) {
        lim = PACHINKO_BALL_LIMIT_HIGH + ((t - PACHINKO_WAVE_LEVEL_BOOST) << 7);
    } else {
        lim = PACHINKO_BALL_LIMIT_BASE + t * PACHINKO_BALL_FALL_PER_LEVEL;
    }

    if (m_ball[i].vel_y <= lim) {
        m_ball[i].vel_y += t * PACHINKO_BALL_ACCEL_PER_LEVEL + PACHINKO_BALL_ACCEL_BASE;
    }

    ball_check_hit_by_bob_omb(i);
    ball_check_pipes(i);
    ball_count_nearby(i);

    m_ball[i].angle = CoreLib::atan2(m_ball[i].vel_y, m_ball[i].vel_x);
    m_ball[i].rotation = m_ball[i].angle - DEG(90);

    ball_aim_at_target(i);
}

void dScMgPachinko_c::ball_state_drift(int i)
{
    ball_check_fall(i);
    if (m_ball[i].started == 0) {
        m_ball[i].started++;
        if (m_wave_level > PACHINKO_WAVE_LEVEL_BOOST)
            m_ball[i].vel_y = ((PACHINKO_RAND(PACHINKO_BALL_FALL_RAND)) << 7) + PACHINKO_BALL_FALL_HIGH_BASE
                    + ((m_wave_level - PACHINKO_WAVE_LEVEL_BOOST) << 7);
        else
            m_ball[i].vel_y = m_wave_level * PACHINKO_BALL_FALL_PER_LEVEL
                    + (((PACHINKO_RAND(PACHINKO_BALL_FALL_RAND)) << 7) + PACHINKO_BALL_FALL_BASE);
        if (PACHINKO_COIN_FLIP() != 0) {
            m_ball[i].vel_x = (m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE;
            m_ball[i].drift_dir = 0;
        } else {
            m_ball[i].vel_x = -((m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE);
            m_ball[i].drift_dir = 0;
        }
        m_ball[i].timer = (PACHINKO_RAND(PACHINKO_DRIFT_TIMER_RAND) << 3) + PACHINKO_DRIFT_TIMER_MIN;
    } else {
        int x;
        m_ball[i].y += m_ball[i].vel_y;
        m_ball[i].x += m_ball[i].vel_x;
        x = m_ball[i].x >> 12;
        if (x > PACHINKO_BALL_WALL_RIGHT) {
            m_ball[i].vel_x = -m_ball[i].vel_x;
            if (m_ball[i].drift_dir != 0) {
                if (m_ball[i].drift_dir == PACHINKO_DRIFT_RIGHT)
                    m_ball[i].drift_dir = PACHINKO_DRIFT_LEFT;
                else
                    m_ball[i].drift_dir = PACHINKO_DRIFT_RIGHT;
            }
            m_ball[i].x = FX32_CONST(240);
        }
        if (x < PACHINKO_BALL_WALL_LEFT) {
            m_ball[i].vel_x = -m_ball[i].vel_x;
            if (m_ball[i].drift_dir != 0) {
                if (m_ball[i].drift_dir == PACHINKO_DRIFT_RIGHT)
                    m_ball[i].drift_dir = PACHINKO_DRIFT_LEFT;
                else
                    m_ball[i].drift_dir = PACHINKO_DRIFT_RIGHT;
            }
            m_ball[i].x = FX32_CONST(16);
        }
        ball_check_hit_by_bob_omb(i);
        ball_check_pipes(i);
        ball_count_nearby(i);
        if (m_ball[i].timer != 0) {
            m_ball[i].timer--;
            if (m_ball[i].vel_x > 0) {
                m_ball[i].rotation -= DEG(0.703125);
                if ((s16)m_ball[i].rotation <= -PACHINKO_ROTATION_LIMIT)
                    m_ball[i].rotation = -DEG(33.75);
            } else if (m_ball[i].vel_x < 0) {
                m_ball[i].rotation += DEG(0.703125);
                if ((s16)m_ball[i].rotation >= PACHINKO_ROTATION_LIMIT)
                    m_ball[i].rotation = DEG(33.75);
            }
            if ((s16)m_ball[i].timer < 0)
                m_ball[i].timer = 0;
            return;
        }
        if (m_ball[i].drift_dir == 0) {
            if (m_ball[i].vel_x > 0) {
                m_ball[i].vel_x -= PACHINKO_BALL_DRIFT_ACCEL;
                m_ball[i].rotation += DEG(0.703125);
                if ((s16)m_ball[i].rotation >= 0)
                    m_ball[i].rotation = 0;
                if (m_ball[i].vel_x <= 0) {
                    m_ball[i].drift_dir = PACHINKO_COIN_FLIP() + 1;
                    m_ball[i].timer = PACHINKO_RAND(PACHINKO_DRIFT_PAUSE_RAND) << 2;
                    m_ball[i].rotation = 0;
                }
            } else if (m_ball[i].vel_x < 0) {
                m_ball[i].vel_x += PACHINKO_BALL_DRIFT_ACCEL;
                m_ball[i].rotation -= DEG(0.703125);
                if ((s16)m_ball[i].rotation < 0)
                    m_ball[i].rotation = 0;
                if (m_ball[i].vel_x >= 0) {
                    m_ball[i].drift_dir = PACHINKO_COIN_FLIP() + 1;
                    m_ball[i].timer = PACHINKO_RAND(PACHINKO_DRIFT_PAUSE_RAND) << 2;
                    m_ball[i].rotation = 0;
                }
            }
        } else if (m_ball[i].drift_dir == 1) {
            m_ball[i].vel_x += PACHINKO_BALL_DRIFT_ACCEL;
            m_ball[i].rotation -= DEG(0.703125);
            if ((s16)m_ball[i].rotation <= -PACHINKO_ROTATION_LIMIT)
                m_ball[i].rotation = -DEG(33.75);
            if (m_ball[i].vel_x >= (m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE) {
                m_ball[i].drift_dir = 0;
                m_ball[i].vel_x = (m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE;
                m_ball[i].timer = (PACHINKO_RAND(PACHINKO_DRIFT_TIMER_RAND) << 3) + PACHINKO_DRIFT_RETURN_MIN;
            }
        } else {
            m_ball[i].vel_x -= PACHINKO_BALL_DRIFT_ACCEL;
            m_ball[i].rotation += DEG(0.703125);
            if ((s16)m_ball[i].rotation >= PACHINKO_ROTATION_LIMIT)
                m_ball[i].rotation = DEG(33.75);
            if (m_ball[i].vel_x <= -((m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE)) {
                m_ball[i].drift_dir = 0;
                m_ball[i].vel_x = -((m_wave_level << 7) + PACHINKO_BALL_SIDE_BASE);
                m_ball[i].timer = (PACHINKO_RAND(PACHINKO_DRIFT_TIMER_RAND) << 3) + PACHINKO_DRIFT_RETURN_MIN;
            }
        }
    }
    ball_aim_at_target(i);
}

void dScMgPachinko_c::ball_state_fall(int i)
{
    if (m_ball[i].started == 0) {
        m_ball[i].started++;
        if (m_wave_level > PACHINKO_WAVE_LEVEL_BOOST) {
            m_ball[i].vel_y = (PACHINKO_RAND(PACHINKO_BALL_FALL_RAND) << 7) + PACHINKO_BALL_FALL_HIGH_BASE
                    + ((m_wave_level - PACHINKO_WAVE_LEVEL_BOOST) << 7);
        } else {
            m_ball[i].vel_y = m_wave_level * PACHINKO_BALL_FALL_PER_LEVEL
                    + ((PACHINKO_RAND(PACHINKO_BALL_FALL_RAND) << 7) + PACHINKO_BALL_FALL_BASE);
        }
    } else {
        m_ball[i].y += m_ball[i].vel_y;
    }
    ball_check_fall(i);
    ball_check_hit_by_bob_omb(i);
    ball_check_pipes(i);
    ball_count_nearby(i);
    ball_aim_at_target(i);
}

void dScMgPachinko_c::ball_state_waiting(int idx)
{
    if (m_ball[idx].timer != 0) {
        m_ball[idx].timer--;
        return;
    }
    m_ball[idx].state = PACHINKO_COIN_FLIP() + 1;
    m_ball[idx].started = 0;
    m_ball[idx].visible = 1;
    m_ball[idx].sprite = 0;
    m_ball[idx].rotation = 0;
    m_ball[idx].spin_radius = 0;
    m_ball[idx].off_x = 0;
    m_ball[idx].off_y = 0;
    m_ball[idx].scale = FX32_CONST(1.0);
    m_ball[idx].fall_played = 0;
}

void dScMgPachinko_c::ball_update_all()
{
    int i;
    for (i = 0; i < BALL_NUM; i++) {
        if (m_ball[i].active != 0) {
            (this->*s_pachinko_ball_state_table[m_ball[i].state])(i);
        }
    }
}

void dScMgPachinko_c::ball_check_hit_by_bob_omb(int i)
{
    int j;

    for (j = 0; j < SHOT_NUM; j++) {
        int delta_x;
        int delta_y;
        s64 distsq;

        if (m_shot[j].active == 0)
            continue;
        if (m_shot[j].state < BOBOMB_FLYING)
            continue;
        delta_x = (m_ball[i].x - m_shot[j].x) >> 12;
        delta_y = (m_ball[i].y - m_shot[j].y) >> 12;
        distsq = (s64)delta_x * (s64)delta_x + (s64)delta_y * (s64)delta_y;
        if (CoreLib::sqrt(distsq) <= PACHINKO_HIT_RADIUS) {
            fx16 cosv;
            fx16 sinv;
            int cc;

            m_ball[i].state = BALL_SPIN_AWAY;
            m_ball[i].rotation = m_shot[j].angle;
            m_ball[i].vel_x = FX_MUL(FX_CosIdx(m_ball[i].rotation >> 4), PACHINKO_SHOT_BALL_SPEED);
            m_ball[i].vel_y = FX_MUL(FX_SinIdx(m_ball[i].rotation >> 4), PACHINKO_SHOT_BALL_SPEED);
            m_ball[i].spin_radius = 0;
            cosv = FX_CosIdx(m_ball[i].rotation >> 4);
            m_ball[i].off_x = FX_MUL(cosv, m_ball[i].spin_radius);
            sinv = FX_SinIdx(m_ball[i].rotation >> 4);
            m_ball[i].off_y = FX_MUL(sinv, m_ball[i].spin_radius);
            cc = m_shot[j].combo;
            if (cc >= PACHINKO_MAX_COMBO)
                cc = PACHINKO_MAX_COMBO;
            play_bank2_at_screen_x(s_pachinko_pop_sfx[cc], m_ball[i].x);
            fx_spawn(m_ball[i].x, m_ball[i].y, PACHINKO_FX_KIND_B, s_pachinko_pop_scores[cc], 0);
            m_shot[j].combo++;
            return;
        }
    }
}

void dScMgPachinko_c::spawn_wave()
{
    int i;
    int ones;
    int tens;

    if (m_wave_timer != 0) {
        m_wave_timer--;
        if ((s16)m_wave_timer < 0)
            m_wave_timer = 0;
        return;
    }
    m_wave_timer = PACHINKO_WAVE_START_DELAY;
    for (i = 0; i < BALL_NUM; i++) {
        u32 ra;
        u32 rb;
        if (m_ball[i].active != 0)
            continue;
        m_ball[i].active = 1;
        ra = random_int_internal(&g_minigame_rng.value);
        rb = random_int_internal(&g_minigame_rng.value);
        m_ball[i].x
                = (s_pachinko_wave_column_x[((rb >> 16) & PACHINKO_RAND_MASK) * PACHINKO_WAVE_COLUMNS >> 15]
                   + (((ra >> 16) & PACHINKO_RAND_MASK) * PACHINKO_WAVE_JITTER_STEPS >> 15)
                           * PACHINKO_WAVE_JITTER_PX)
                << 12;
        m_ball[i].y = -FX32_CONST(256);
        m_ball[i].vel_x = 0;
        m_ball[i].vel_y = 0;
        m_ball[i].state = BALL_WAITING;
        m_ball[i].started = 0;
        ra = random_int_internal(&g_minigame_rng.value);
        m_ball[i].timer = (((ra >> 16) & PACHINKO_RAND_MASK) * 8 >> 15) << 4;
        m_ball[i].rotation = 0;
        m_ball[i].sound = 0;
        m_ball[i].level = m_wave_level;
        m_wave_spawns++;
        if (m_wave_level == 0)
            break;
        {
            int r = PACHINKO_RAND(PACHINKO_WAVE_SLOT_ROWS);
            int lvl = m_wave_level >> 1;
            if (lvl >= PACHINKO_WAVE_LEVEL_CAP)
                lvl = PACHINKO_WAVE_LEVEL_CAP;
            if (s_pachinko_wave_slots[r + lvl * 4] == 0)
                break;
        }
        if (PACHINKO_COIN_FLIP()) {
            m_ball[i].x = FX32_CONST(256);
            m_ball[i].angle = PACHINKO_DOWN_ANGLE - ((PACHINKO_RAND(PACHINKO_ANGLE_STEPS) + 1) << 9);
        } else {
            m_ball[i].x = 0;
            m_ball[i].angle = ((PACHINKO_RAND(PACHINKO_ANGLE_STEPS) + 1) << 9) + PACHINKO_DOWN_ANGLE;
        }
        m_ball[i].spin_radius = 0;
        m_ball[i].off_x = 0;
        m_ball[i].off_y = 0;
        m_ball[i].rotation = m_ball[i].angle - DEG(90);
        m_ball[i].y = -FX32_CONST(96);
        m_ball[i].vel_x = FX_MUL(FX_CosIdx(m_ball[i].angle >> 4), PACHINKO_WAVE_BALL_SPEED);
        m_ball[i].vel_y = FX_MUL(FX_SinIdx(m_ball[i].angle >> 4), PACHINKO_WAVE_BALL_SPEED);
        m_ball[i].state = BALL_DIVE;
        m_ball[i].visible = 1;
        m_ball[i].sprite = 0;
        m_ball[i].scale = FX32_CONST(1.0);
        m_ball[i].timer = PACHINKO_BALL_POP_FRAMES;
        break;
    }
    ones = m_wave_spawns;
    for (tens = 0; ones >= PACHINKO_SPAWNS_PER_LEVEL; tens++)
        ones -= PACHINKO_SPAWNS_PER_LEVEL;
    if (tens != 0 && ones == 0)
        m_wave_level++;
    if (m_wave_level > PACHINKO_WAVE_LEVEL_LIMIT)
        m_wave_level = PACHINKO_WAVE_LEVEL_LIMIT - 1;
    m_wave_timer -= m_wave_level << 2;
    if ((s16)m_wave_timer <= PACHINKO_MIN_WAVE_DELAY)
        m_wave_timer = PACHINKO_MIN_WAVE_DELAY;
}

void dScMgPachinko_c::bob_omb_clear_all()
{
    int i;
    for (i = 0; i < SHOT_NUM; i++) {
        m_shot[i].active = 0;
        m_shot[i].visible = 0;
    }
}

void dScMgPachinko_c::bob_omb_draw_all()
{
    int i;
    for (i = 0; i < SHOT_NUM; i++) {
        if (m_shot[i].visible == 0)
            continue;
        mg_render_sprite_both_scaled(
                s_pachinko_bob_omb_sprites, m_shot[i].x >> 12, m_shot[i].y >> 12, -1, -1, FX32_CONST(1.0), 0
        );
    }
}

void dScMgPachinko_c::bob_omb_update_all()
{
    int i;
    for (i = 0; i < SHOT_NUM; i++) {
        if (m_shot[i].active != 0) {
            (this->*s_pachinko_bob_omb_state_table[m_shot[i].state])(i);
        }
    }
}

void dScMgPachinko_c::count_launch()
{
    if (m_play_started == 0)
        m_play_started += 1;
}

void dScMgPachinko_c::bob_omb_state_wait_grab(int i)
{
    unsigned int slot = g_active_player_slot;
    int grabbed = 0;
    int delta_x, delta_y;

    if (g_touch_info[slot].held != 0)
        grabbed = g_touch_info[slot].edge != 0;
    if (grabbed != 0) {
        delta_x = (m_shot[i].x >> 12) - g_touch_info[slot].x;
        delta_y = (m_shot[i].y >> 12) - g_touch_info[slot].y;
        m_shot[i].state = BOBOMB_AIM;
        m_shot[i].off_x = delta_x << 12;
        m_shot[i].off_y = delta_y << 12;
        m_shot[i].combo = 0;
    }
    draw_aim_line();
}

#pragma push
#pragma opt_propagation off

void dScMgPachinko_c::bob_omb_state_aim(int i)
{
    char* c = (char*)this;
    s32 cx;
    s32* py;
    s32 cy;
    u32 idx = g_active_player_slot;

    if (g_touch_info[idx].held != 0) {
        int off = i * PACHINKO_SHOT_STRIDE;
        s32 vy, vx;

        cx = g_touch_info[idx].x;
        cy = g_touch_info[idx].y;
        s32 grab = *(s32*)(c + SHOT_OFF(off_x) + off);
        DScMgPachinkoShot* shot = (DScMgPachinkoShot*)((char*)m_shot + off);
        shot->x = (cx << 12) + grab;
        *(s32*)(c + SHOT_OFF(y) + off) = (cy << 12) + *(s32*)(c + SHOT_OFF(off_y) + off);

        vy = *(s32*)(c + SHOT_OFF(y) + off) >> 12;
        vx = *(s32*)(c + SHOT_OFF(x) + off) >> 12;
        if (vx >= PACHINKO_DRAG_MAX_X)
            shot->x = FX32_CONST(248);
        py = (s32*)(c + SHOT_OFF(y) + off);
        if (vx <= PACHINKO_DRAG_MIN_X)
            shot->x = FX32_CONST(8);
        if (vy >= PACHINKO_DRAG_MAX_Y)
            *py = FX32_CONST(184);
        if (vy <= PACHINKO_DRAG_MIN_Y)
            *py = FX32_CONST(8);

        {
            s32 nx = (*(s32*)(c + SHOT_OFF(x) + off) >> 12) - g_touch_info[g_active_player_slot].x;
            s32 ny = (*(s32*)(c + SHOT_OFF(y) + off) >> 12) - g_touch_info[g_active_player_slot].y;

            *(s32*)(c + SHOT_OFF(off_x) + off) = nx << 12;
            *(s32*)(c + SHOT_OFF(off_y) + off) = ny << 12;
        }

        {
            s32 delta_y = PACHINKO_LAUNCH_X - (*(s32*)(c + SHOT_OFF(x) + off) >> 12);
            s32 delta_x = PACHINKO_LAUNCH_Y - (*(s32*)(c + SHOT_OFF(y) + off) >> 12);
            s32 dist = CoreLib::sqrt((delta_y * delta_y + delta_x * delta_x));
            s32 prev = *(s32*)(c + SHOT_OFF(dist) + off);

            *(s32*)(c + SHOT_OFF(dist) + off) = dist;
            if (dist > prev) {
                if (dist > prev + PACHINKO_PULL_FAST_DELTA)
                    *(s32*)(c + SHOT_OFF(sound) + off) = sound_play_if_not_active(
                            *(s32*)(c + SHOT_OFF(sound) + off), NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_HIKU, 0
                    );
                else
                    *(s32*)(c + SHOT_OFF(sound) + off) = sound_play_if_not_active(
                            *(s32*)(c + SHOT_OFF(sound) + off), NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_TAME, 0
                    );
            }
        }
    } else {
        int off = i * PACHINKO_SHOT_STRIDE;
        s32 delta_y, delta_x, dist;

        *(u8*)(c + SHOT_OFF(state) + off) = BOBOMB_FLYING;
        delta_y = PACHINKO_LAUNCH_X - (*(s32*)(c + SHOT_OFF(x) + off) >> 12);
        delta_x = PACHINKO_LAUNCH_Y - (*(s32*)(c + SHOT_OFF(y) + off) >> 12);
        dist = CoreLib::sqrt((delta_y * delta_y + delta_x * delta_x));
        if (dist >= PACHINKO_MIN_PULL) {
            {
                s16 ang = CoreLib::atan2(delta_x, delta_y);
                ((DScMgPachinkoShot*)((char*)m_shot + off))->angle = ang;
            }
            *(s32*)(c + SHOT_OFF(speed) + off) = CoreLib::sqrt((delta_y * delta_y + delta_x * delta_x)) << 8;
            *(s32*)(c + SHOT_OFF(speed) + off) += *(s32*)(c + SHOT_OFF(speed) + off) >> 2;
            *(s32*)(c + SHOT_OFF(speed) + off) += *(s32*)(c + SHOT_OFF(speed) + off) >> 2;
            *(s32*)(c + SHOT_OFF(speed) + off) += *(s32*)(c + SHOT_OFF(speed) + off) >> 2;
            if (*(s32*)(c + SHOT_OFF(speed) + off) >= PACHINKO_MAX_SHOT_SPEED)
                *(s32*)(c + SHOT_OFF(speed) + off) = PACHINKO_MAX_SHOT_SPEED;
            m_next_ball_delay = (u16)(*(s32*)(c + SHOT_OFF(speed) + off) >> 10);
            if (m_next_ball_delay == 0)
                m_next_ball_delay = 1;
            m_unused5_c31 = 0;
            {
                int ai = (*(u16*)(c + SHOT_OFF(angle) + off) >> 4) * 2 + 1;
                *(s32*)(c + SHOT_OFF(vel_x) + off)
                        = FX_MUL(FX_SinCosTable_[ai], *(s32*)(c + SHOT_OFF(speed) + off));
            }
            {
                const s16* sp = &FX_SinCosTable_[(*(u16*)(c + SHOT_OFF(angle) + off) >> 4) * 2];
                *(s32*)(c + SHOT_OFF(vel_y) + off) = FX_MUL(*sp, *(s32*)(c + SHOT_OFF(speed) + off));
            }
            *(s16*)(c + SHOT_OFF(timer) + off) = 0;
            if (dist >= PACHINKO_STRONG_PULL)
                Audio::play_bank2_2_d(NCS_SE_MGM_PCH_BALL2);
            else
                Audio::play_bank2_2_d(NCS_SE_MGM_PCH_BALL1);
        } else {
            *(s32*)(c + SHOT_OFF(x) + off) = FX32_CONST(128);
            *(s32*)(c + SHOT_OFF(y) + off) = FX32_CONST(40);
            *(u8*)(c + SHOT_OFF(state) + off) = 0;
        }
    }
    draw_aim_line();
}
#pragma pop

void dScMgPachinko_c::bob_omb_state_flying(int idx)
{
    int old;
    int x, y;

    m_shot[idx].x += m_shot[idx].vel_x;
    m_shot[idx].y += m_shot[idx].vel_y;
    m_shot[idx].gravity += PACHINKO_GRAVITY_STEP;
    old = m_shot[idx].vel_y;
    m_shot[idx].vel_y = old + m_shot[idx].gravity;
    if (m_shot[idx].vel_y >= FX32_CONST(8))
        m_shot[idx].vel_y = FX32_CONST(8);

    m_shot[idx].angle = CoreLib::atan2(m_shot[idx].vel_y >> 12, m_shot[idx].vel_x >> 12);

    if (old < 0 && m_shot[idx].vel_y >= 0)
        m_shot[idx].timer = PACHINKO_SHOT_FRAMES;

    if (m_shot[idx].timer != 0) {
        m_shot[idx].timer--;
        if ((s16)m_shot[idx].timer <= 0)
            m_shot[idx].state = BOBOMB_REMOVE;
    }

    x = m_shot[idx].x >> 12;
    y = m_shot[idx].y >> 12;
    if (y <= -PACHINKO_OFFSCREEN_TOP_Y)
        m_shot[idx].state = BOBOMB_REMOVE;
    if (y >= PACHINKO_OFFSCREEN_BOTTOM_Y)
        m_shot[idx].state = BOBOMB_REMOVE;
    if (x >= PACHINKO_OFFSCREEN_RIGHT_X || x <= -PACHINKO_OFFSCREEN_LEFT_X)
        m_shot[idx].state = BOBOMB_REMOVE;

    clear_aim_line();
    if (m_aim_shot != 0)
        draw_aim_line();
}

void dScMgPachinko_c::bob_omb_state_fall_away(int i)
{
    int n = i * PACHINKO_SHOT_STRIDE;
    u16 v;
    m_shot[i].speed = m_shot[i].speed + m_shot[i].gravity;
    m_shot[i].gravity = m_shot[i].gravity + PACHINKO_GRAVITY_STEP;
    m_shot[i].x += FX_MUL(FX_CosIdx(m_shot[i].angle >> 4), FX32_CONST(0.5));
    {
        fx16 s = FX_SinIdx(m_shot[i].angle >> 4);
        m_shot[i].y += FX_MUL(s, m_shot[i].speed);
    }
    v = m_shot[i].timer;
    if (v != 0) {
        m_shot[i].timer = v - 1;
        if ((s16)m_shot[i].timer < 0)
            m_shot[i].timer = 0;
    } else {
        m_shot[i].state = BOBOMB_REMOVE;
    }
}

void dScMgPachinko_c::bob_omb_state_remove(int idx)
{
    m_shot[idx].active = 0;
    m_shot[idx].visible = 0;
}

void dScMgPachinko_c::update_next_ball()
{
    int i;

    if (m_next_ball_delay == 0)
        return;
    m_next_ball_delay--;
    if ((s16)m_next_ball_delay > 0)
        return;
    m_next_ball_delay = 0;

    for (i = 0; i < SHOT_NUM; i++) {
        if (m_shot[i].active == 0) {
            m_shot[i].active = 1;
            m_shot[i].visible = 1;
            m_shot[i].state = BOBOMB_WAIT_GRAB;
            m_shot[i].gravity = 0;
            m_shot[i].x = FX32_CONST(128);
            m_shot[i].y = FX32_CONST(40);
            m_shot[i].off_x = 0;
            m_shot[i].off_y = 0;
            m_shot[i].combo = 0;
            m_shot[i].vel_x = 0;
            m_shot[i].vel_y = 0;
            m_shot[i].timer = 0;
            m_shot[i].sound = 0;
            m_shot[i].dist = PACHINKO_INITIAL_PREV_DIST;
            m_aim_shot = i + 1;
            if (m_balls_served != 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_BOMB_LOAD_BALL);
                return;
            }
            m_balls_served++;
            return;
        }
    }
}

void dScMgPachinko_c::reset_round()
{
    int i, j, k, l, m, n;

    m_phase = PACHINKO_SETUP;

    for (i = 0; i < POPUP_NUM; i++) {
        m_popup[i].x = 0;
        m_popup[i].y = 0;
        m_popup[i].points = 0;
        m_popup[i].timer = 0;
    }

    for (j = 0; j < PACHINKO_NUM_ROWS; j++) {
        m_row[j].active = 0;
        m_row[j].visible = 0;
    }

    for (k = 0; k < PACHINKO_NUM_PIPES; k++) {
        m_pipe[k].x = 0;
        m_pipe[k].y = 0;
        m_pipe[k].vel = 0;
        m_pipe[k].vel_y = 0;
        m_pipe[k].timer = 0;
        m_pipe[k].sprite = 0;
        m_pipe[k].state = PIPE_PICK;
        m_pipe[k].pad12 = 0;
        m_pipe[k].active = 0;
        m_pipe[k].visible = 0;
    }

    for (l = 0; l < SHOT_NUM; l++) {
        m_shot[l].x = 0;
        m_shot[l].y = 0;
        m_shot[l].prev_x = 0;
        m_shot[l].prev_y = 0;
        m_shot[l].speed = 0;
        m_shot[l].gravity = 0;
        m_shot[l].angle = 0;
        m_shot[l].timer = 0;
        m_shot[l].active = 0;
        m_shot[l].state = BOBOMB_WAIT_GRAB;
        m_shot[l].visible = 0;
    }

    for (m = 0; m < BALL_NUM; m++) {
        m_ball[m].active = 0;
        m_ball[m].visible = 0;
        m_ball[m].state = BALL_WAITING;
    }

    for (n = 0; n < FX_NUM; n++) {
        m_fx[n].active = 0;
        m_fx[n].visible = 0;
    }

    m_flyer[0].active = 0;
    m_flyer[0].state = FLYER_WAITING;
    m_flyer[0].visible = 0;
    m_end_timer = 0;
    m_unused5_c22 = 0;
    m_unused5_c1_e = 0;
    m_unused5_c30 = 0;
    m_unused5_c31 = 0;
    m_play_started = 0;
    m_wave_timer = 0;
    m_flyer_out = 0;
    m_wave_spawns = 0;
    m_wave_level = 0;
    m_hit_pause = 0;
    m_balls_served = 0;

    mg_submit_score(0);
    target_hide_all();
    bg_stop();
    bg_start();
}

void dScMgPachinko_c::start_round(int n)
{
    const dScMgPachinko_c* ro = this;

    m_phase = PACHINKO_SETUP;
    if (n == MG_STATE_ROUND_CLEAR_TOP) {
        m_level = ro->m_level + 1;
        if (m_level > PACHINKO_MAX_LEVEL)
            m_level = PACHINKO_MAX_LEVEL;
    } else {
        m_level = 0;
        if (m_level > PACHINKO_MAX_LEVEL)
            m_level = PACHINKO_MAX_LEVEL;
    }
    bg_stop();
    bg_start();
}

s32 dScMgPachinko_c::render()
{
    draw_top_record();
    draw_score();
    fx_draw_all();
    popup_draw_all();
    bob_omb_draw_all();
    flyer_draw();
    ball_draw_all();
    target_draw_all();
    pipe_draw_all();
    deco_draw_all();
    return 1;
}

s32 dScMgPachinko_c::behavior()
{
    switch (m_phase) {
        case PACHINKO_SETUP:
            free_gfx_slots_by_id(MG_BANNER_NONE);
            reset_round();
            pipe_reset_all();
            target_show_all();
            m_phase = PACHINKO_PLAY;
            m_next_ball_delay = PACHINKO_FIRST_BALL_DELAY;
            m_wave_timer = PACHINKO_FIRST_WAVE_DELAY;
            break;
        case PACHINKO_PLAY:
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
            if (m_hit_pause != 0) {
                fx_update_all();
                m_hit_pause--;
            } else {
                spawn_wave();
                count_launch();
                update_next_ball();
                bob_omb_update_all();
                ball_update_all();
                target_choose();
                flyer_update();
                pipe_update_all();
                popup_update_all();
                check_targets_left();
                fx_update_all();
            }
            break;
        case PACHINKO_RESULTS:
            if (m_end_timer != 0) {
                m_end_timer--;
                if ((s16)m_end_timer <= 0) {
                    mg_set_shared_state(MG_STATE_RESULTS);
                    m_prompt_enabled = 0;
                }
            }
            fx_update_all();
            ball_update_all();
            flyer_update();
            pipe_update_all();
            popup_update_all();
            break;
    }
    bg_update();
    return 1;
}

s32 dScMgPachinko_c::init_resources()
{
    char* b;
    char* dst;
    volatile u16 fill_scr;
    volatile u16 fill_zero;
    volatile u16 fill_idx;
    void* obj_char;
    void* obj_pltt;
    void* f;
    int n;
    int y;
    int x;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN);
    decompress_lz16(f, (void*)G2_GetBG3CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(f, PACHINKO_BG_PLTT_OFFSET, PACHINKO_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(f, 0, PACHINKO_SCREEN_BYTES);
    deallocate(f);

    G2_SetBG2Priority(1);
    G2_BG2Mosaic(false);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x18000
    );

    f = load_file(ASSET_D_2D_MG_BG_KOOPA_SHIP_UP_NCG_BIN);
    decompress_lz16(f, G2_GetBG2CharPtr());
    deallocate(f);

    b = (char*)G2_GetBG2ScrPtr();
    fill_scr = PACHINKO_BG2_FILL;
    MI_CpuFill16(b, fill_scr, PACHINKO_BG2_FILL_BYTES);

    f = load_file(ASSET_D_2D_KOOPA_SHIP_UP_NSC_BIN);
    GX_LoadBG2Scr(f, 0, PACHINKO_SCREEN_BYTES);
    deallocate(f);

    obj_char = load_file(ASSET_D_2D_MG_PACHINKO_NCG_BIN);
    obj_pltt = load_file(ASSET_D_2D_MG_PACHINKO_NCL_BIN);
    decompress_lz16(obj_char, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_pltt, 0, PACHINKO_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x18000
    );

    init_brush(0, MG_BRUSH_BG2, 0);

    b = (char*)G2S_GetBG2CharPtr();
    fill_zero = 0;
    MI_CpuFill16(b, fill_zero, PACHINKO_BG2_BYTES);

    n = 0;
    for (y = 0; y < PACHINKO_SCREEN_ROWS; y++) {
        for (x = 0; x < PACHINKO_SCREEN_COLS; x++) {
            dst = (char*)((u16*)G2S_GetBG2ScrPtr() + x + y * 0x20);
            fill_idx = n;
            MI_CpuFill16(dst, fill_idx, sizeof(u16));
            n++;
        }
    }

    G2S_SetBG3Priority(PACHINKO_SUB_BG3_PRIORITY);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x08000
    );

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN);
    decompress_lz16(f, (void*)G2S_GetBG3CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(f, PACHINKO_BG_PLTT_OFFSET, PACHINKO_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(f, 0, PACHINKO_SCREEN_BYTES);
    deallocate(f);

    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x3000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );

    f = load_file(ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN);
    GXS_LoadBG0Scr(f, 0, PACHINKO_SCREEN_BYTES);
    deallocate(f);

    decompress_lz16(obj_char, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(obj_pltt, 0, PACHINKO_OBJ_PLTT_BYTES);
    deallocate(obj_char);
    deallocate(obj_pltt);

    reset_round();
    pipe_reset_all();
    target_show_all();
    mg_set_top_screen_y_offset(PACHINKO_TOP_SCREEN_Y_OFFSET);

    m_run_during_fade = 1;
    m_next_ball_delay = PACHINKO_FIRST_BALL_DELAY;
    m_wave_timer = PACHINKO_FIRST_WAVE_DELAY;
    m_phase = PACHINKO_PLAY;
    m_run_during_fade = 1;
    return 1;
}

void* d_sc_mg_pachinko_c_class_init()
{
    return new dScMgPachinko_c;
}

BaseSpawnInfo<void> g_profile_mg_pachinko = { d_sc_mg_pachinko_c_class_init, 368, 368 };

PMF s_pachinko_bob_omb_state_table[5] = {
    &dScMgPachinko_c::bob_omb_state_wait_grab, &dScMgPachinko_c::bob_omb_state_aim,
    &dScMgPachinko_c::bob_omb_state_flying,    &dScMgPachinko_c::bob_omb_state_fall_away,
    &dScMgPachinko_c::bob_omb_state_remove,
};
PMF s_pachinko_ball_state_table[7] = {
    &dScMgPachinko_c::ball_state_waiting, &dScMgPachinko_c::ball_state_fall,
    &dScMgPachinko_c::ball_state_drift,   &dScMgPachinko_c::ball_state_dive,
    &dScMgPachinko_c::ball_state_glide,   &dScMgPachinko_c::ball_state_spin_away,
    &dScMgPachinko_c::ball_state_pop,
};
PMF s_pachinko_pipe_state_table[4] = {
    &dScMgPachinko_c::pipe_state_pick,
    &dScMgPachinko_c::pipe_state_rise,
    &dScMgPachinko_c::pipe_state_sink,
    &dScMgPachinko_c::pipe_state_idle,
};
PMF s_pachinko_flyer_state_table[5] = {
    &dScMgPachinko_c::flyer_state_waiting, &dScMgPachinko_c::flyer_state_descend,
    &dScMgPachinko_c::flyer_state_cross,   &dScMgPachinko_c::flyer_state_pause,
    &dScMgPachinko_c::flyer_state_leave,
};
PMF s_pachinko_bg_state_table[4] = {
    &dScMgPachinko_c::bg_state_waiting,
    &dScMgPachinko_c::bg_state_rise_in,
    &dScMgPachinko_c::bg_state_scroll,
    &dScMgPachinko_c::bg_state_sink_out,
};
