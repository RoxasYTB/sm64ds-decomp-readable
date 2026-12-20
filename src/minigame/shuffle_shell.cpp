enum DScMgCurlingCAssetId {
    ASSET_D_2D_MG_BG_CURLING1_LEFT_NSC_BIN = 0x002d,
    ASSET_D_2D_MG_BG_CURLING1_NCL_BIN = 0x002f,
    ASSET_D_2D_MG_BG_CURLING1_NSC_BIN = 0x0030,
    ASSET_D_2D_MG_BG_CURLING1_RIGHT_NSC_BIN = 0x0031,
    ASSET_D_2D_MG_BG_CURLING2_NCL_BIN = 0x0033,
    ASSET_D_2D_MG_BG_CURLING2_NSC_BIN = 0x0034,
    ASSET_D_2D_MG_CURLING_NCG_BIN = 0x00c7,
    ASSET_D_2D_MG_CURLING_NCL_BIN = 0x00c8
};

#pragma defer_codegen off

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "minigame/shuffle_shell.h"
#include "engine/render/sprite_attributes.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_2d.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "audio/sound_ids.h"

#define CURLING_NUM_THROWS      5
#define CURLING_NUM_HOUSES      3
#define CURLING_NONE            0xff
#define CURLING_STATE_DELAY     64
#define CURLING_RESULT_DELAY    128
#define CURLING_SCORE_DELAY     192
#define CURLING_MAX_VOLUME      0x7f
#define CURLING_HALF_VOLUME     0x3f
#define CURLING_BIT_TIMER_RANGE 32
#define CURLING_BIT_TIMER_BASE  32
#define CURLING_BIT_DRAG        8
#define CURLING_BIT_NUM_DRIFT_STATES 2
#define CURLING_BIT_HOLD_RANGE  16
#define CURLING_BIT_RESPAWN_Y   0xc8
#define CURLING_BIT_NUM_SPRITES 5
#define CURLING_AIM_MARKER_ORIGIN_X 32
#define CURLING_AIM_MARKER_ORIGIN_Y 8
#define CURLING_SWING_REVERSE_PX 10
#define CURLING_SWING_SOUND_FRAMES 6
#define CURLING_BIT_FALL_SPEED_RANGE 16
#define CURLING_BIT_DRIFT_SPEED_RANGE 32
#define CURLING_BIT_HOLD_GROUP_MASK 7
#define CURLING_BIT_HOLD_JITTER 48
#define CURLING_SWING_SPEED_GAIN 9
#define CURLING_SHADOW_PRIORITY 2
#define CURLING_SLIDE_MARGIN 0x20
#define CURLING_GLIDE_PARAM_MAX 0xfa
#define CURLING_GLIDE_SPEED_FULL 0xc0
#define CURLING_GLIDE_TRACK 7
#define CURLING_SHADOW_DY       8
#define CURLING_STONE_MIN_X     0xe
#define CURLING_STONE_MAX_X     0xf2
#define CURLING_MAX_SWING_SPEED 0xc000
#define CURLING_MIN_FRICTION    0x1c
#define CURLING_MIN_EDGE_FRICTION 0x180
#define CURLING_HIT_TRACK       5
#define CURLING_BG2_PRIORITY    2

#define CURLING_RING_BULLSEYE   8
#define CURLING_RING_INNER      0x18
#define CURLING_RING_MIDDLE     0x28
#define CURLING_RING_OUTER      0x38
#define CURLING_POINTS_BULLSEYE 1000
#define CURLING_POINTS_INNER    500
#define CURLING_POINTS_MIDDLE   300
#define CURLING_POINTS_OUTER    100

#define CURLING_STONE_DIAMETER   0x18
#define CURLING_STONE_SEPARATION 0x1a
#define CURLING_STONE_RADIUS     0xc
#define CURLING_SHEET_W          0x100
#define CURLING_SHEET_TOP        0xe0
#define CURLING_SHEET_BOTTOM     0xc0
#define CURLING_GRAB_HALF_W      0x2e
#define CURLING_GRAB_HALF_H      0x14

#define CURLING_COUNT_X          0x80
#define CURLING_COUNT_Y          0x60
#define CURLING_LEFT_STONE_Y     176
#define CURLING_LEFT_SHADOW_Y    184

#define CURLING_BLEND_PLANE2_MAIN 0xd
#define CURLING_BLEND_PLANE2_SUB  4
#define CURLING_BLEND_EV1         2
#define CURLING_BLEND_EV2         0x10
#define CURLING_BG_PLTT_OFFSET    0x60
#define CURLING_BG_PLTT_BYTES     0x1a0
#define CURLING_SCREEN_BYTES      0x800
#define CURLING_OBJ_PLTT_BYTES    0x100
#define CURLING_TOP_SCREEN_Y_OFFSET 0x20

#define CURLING_SWING_READY    0
#define CURLING_SWING_REVERSED 1
#define CURLING_SWING_STROKE   2

#define CURLING_BIT_COUNT 50

#define CURLING_STONE_WAIT_RELEASE 0
#define CURLING_STONE_SLIDE        1
#define CURLING_STONE_COLLIDE      2
#define CURLING_STONE_DRAG         3

#define CURLING_SCENE_START_ROUND 0
#define CURLING_SCENE_PLAY        1
#define CURLING_SCENE_SCORE       2
#define CURLING_SCENE_END         3
#define CURLING_SCENE_IDLE        4

#define BIT_DRIFT_PAUSE 0
#define BIT_DRIFT_RIGHT 1
#define BIT_DRIFT_LEFT  2
#define BIT_DRIFT_STOP  3

#define BIT_FALL_START     0
#define BIT_FALL_SPEED_UP  1
#define BIT_FALL_SLOW_DOWN 2

typedef void (dScMgCurling_c::*PMF)(int);
typedef void (dScMgCurling_c::*PMF0)();

#define CURL_RAND(n) (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n)) >> 15)

extern "C" {
extern int mg_get_submitted_score(void);
extern void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, Mat2x2* matrix);
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern void mg_draw_number_rotated(int x, int y, int value, int screen, int priority, int scale, u16 angle);
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern void play_bank2_at_screen_x(int a, int b);
struct Mat2x2;
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern int mg_is_new_record(void);
extern void mg_set_shared_state(int state);
extern void mg_submit_score(int score);
extern int mg_get_top_record(void);
extern void mg_draw_top_left_counter(int self);
extern void* ov004_load_file_by_path(const char* path);
extern void mg_set_top_screen_y_offset(int a);

extern void decompress_lz16(const void* src, void* dst);
extern void* load_file(int handle);
extern void deallocate(void* ptr);
extern void ov004_deallocate(void* ptr);

extern const unsigned char s_curling_bit_a_states[2] = { 1, 2 };
extern const unsigned char s_curling_bit_b_states[2] = { 1, 2 };
extern const u8 s_curling_score_delays[5] = { 120, 96, 72, 48, 24 };
extern const int s_curling_bit_kinds[2] = { 1, 2 };
extern const int s_curling_stones_left_x[4] = { 16, 48, 208, 240 };
extern const int s_curling_slide_zone_edges[5] = { 160, 128, 96, 64, 32 };
extern const int s_curling_slide_shift_left[5] = { 4, 5, 6, 7, 8 };
extern const int s_curling_slide_shift_right[5] = { 8, 7, 6, 6, 4 };
extern const int s_curling_slide_min_left[5] = { 384, 320, 256, 192, 128 };
extern const int s_curling_slide_min_right[5] = { 128, 192, 256, 320, 384 };
extern const int s_curling_house_spots[6] = { 128, 96, 56, 56, 200, 56 };
extern OamEntry* s_curling_bit_sprites[];
extern OamEntry s_curling_aim_marker_sprites[];
extern unsigned char g_main_screen_layers;
extern unsigned char g_sub_screen_layers;
extern char s_curling_mg_dir_path;
extern char s_curling_bg_curling2_ncg_path;
extern PMF0 s_curling_aim_table[];
extern PMF s_curling_bit_kind_table[];
extern PMF s_curling_bit_state_table[];
extern PMF s_curling_bit_b_state_table[];
extern PMF s_curling_stone_table[];
extern PMF s_curling_bit_a_state_table[];
extern PMF0 s_curling_scene_table[];
}

OamEntry s_curling_stone_left_sprite = { 0x00f0, 0x81f0, 0x2000, 0x0000 };
OamEntry s_curling_stone_left_shadow_sprite = { 0x04f0, 0x81f0, 0x3404, 0x0000 };

extern int screen_x_to_pan(int a);
extern void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

namespace CoreLib {
s16 atan2(s32, s32);
int sqrt(u64 value);
}
namespace Audio {
u32 play_bank2_2_d(u32 id);
}

dScMgCurling_c::~dScMgCurling_c()
{ }

void dScMgCurling_c::bit_draw_all()
{
    int i;
    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        if (m_bit[i].visible) {
            int x = m_bit[i].x >> 0xc;
            int y = m_bit[i].y >> 0xc;
            mg_render_sub_sprite_mtx(s_curling_bit_sprites[m_bit[i].sprite_a], x, y, 0);
            draw_oam_sprite(s_curling_bit_sprites[m_bit[i].sprite_b], x, y, 0);
        }
    }
}

void dScMgCurling_c::bit_state_fall_slow_down(int index)
{
    if (m_bit[index].fall_timer != 0) {
        m_bit[index].fall_timer--;
        if ((s16)m_bit[index].fall_timer < 0)
            m_bit[index].fall_timer = 0;
        return;
    }
    if (m_bit[index].vy > FX32_CONST(0.0625)) {
        m_bit[index].vy -= FX32_CONST(0.00390625);
        if ((s16)m_bit[index].vy < FX32_CONST(0.0625))
            m_bit[index].vy = FX32_CONST(0.0625);
        return;
    }
    m_bit[index].fall_state = BIT_FALL_START;
}

void dScMgCurling_c::bit_state_fall_speed_up(int index)
{
    if (m_bit[index].fall_speed > m_bit[index].vy) {
        m_bit[index].vy += FX32_CONST(0.00390625);
        if (m_bit[index].fall_speed > m_bit[index].vy)
            m_bit[index].vy = m_bit[index].fall_speed;
    }
    if (m_bit[index].fall_timer != 0) {
        m_bit[index].fall_timer--;
        if ((s16)m_bit[index].fall_timer < 0)
            m_bit[index].fall_timer = 0;
        return;
    }
    m_bit[index].fall_state = BIT_FALL_SLOW_DOWN;
    m_bit[index].fall_timer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::bit_state_fall_start(int index)
{
    m_bit[index].vy = 0;
    m_bit[index].fall_speed = (CURL_RAND(CURLING_BIT_FALL_SPEED_RANGE) << 4) + FX32_CONST(0.1875);
    m_bit[index].fall_state = BIT_FALL_SPEED_UP;
    m_bit[index].fall_timer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::bit_a_state_drift_stop(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].drift_timer--;
        if ((s16)m_bit[index].drift_timer < 0)
            m_bit[index].drift_timer = 0;
        return;
    }
    if (m_bit[index].vx > 0) {
        m_bit[index].vx -= CURLING_BIT_DRAG;
        if ((s16)m_bit[index].vx < 0)
            m_bit[index].vx = 0;
        return;
    }
    if (m_bit[index].vx < 0) {
        m_bit[index].vx += CURLING_BIT_DRAG;
        if (m_bit[index].vx > 0)
            m_bit[index].vx = 0;
        return;
    }
    m_bit[index].drift_state = BIT_DRIFT_PAUSE;
}

void dScMgCurling_c::bit_a_state_drift_left(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].hold_timer--;
        if ((s16)m_bit[index].hold_timer < 0)
            m_bit[index].hold_timer = 0;
        return;
    }
    if (m_bit[index].vx > -FX32_CONST(0.1875)) {
        m_bit[index].vx -= CURLING_BIT_DRAG;
        if (m_bit[index].vx <= -FX32_CONST(0.1875))
            m_bit[index].vx = FX32_CONST(0.1875);
    }
    if (m_bit[index].drift_timer != 0) {
        m_bit[index].drift_timer--;
        if ((s16)m_bit[index].drift_timer < 0)
            m_bit[index].drift_timer = 0;
        return;
    }
    m_bit[index].drift_state = BIT_DRIFT_STOP;
    m_bit[index].drift_timer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::bit_a_state_drift_right(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].hold_timer--;
        if ((s16)m_bit[index].hold_timer < 0)
            m_bit[index].hold_timer = 0;
        return;
    }
    if (m_bit[index].vx < FX32_CONST(0.1875)) {
        m_bit[index].vx += CURLING_BIT_DRAG;
        if (m_bit[index].vx >= FX32_CONST(0.1875))
            m_bit[index].vx = FX32_CONST(0.1875);
    }
    if (m_bit[index].drift_timer != 0) {
        m_bit[index].drift_timer--;
        if ((s16)m_bit[index].drift_timer < 0)
            m_bit[index].drift_timer = 0;
        return;
    }
    m_bit[index].drift_state = BIT_DRIFT_STOP;
    m_bit[index].drift_timer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::bit_a_state_pause(int index)
{
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].hold_timer--;
        if ((s16)m_bit[index].hold_timer < 0)
            m_bit[index].hold_timer = 0;
        return;
    }
    m_bit[index].vx = 0;
    m_bit[index].drift_state = s_curling_bit_a_states[CURL_RAND(CURLING_BIT_NUM_DRIFT_STATES)];
    m_bit[index].hold_timer = (u8)CURL_RAND(CURLING_BIT_HOLD_RANGE);
    m_bit[index].drift_timer = (u8)(CURL_RAND(64) + 96);
}

void dScMgCurling_c::bit_run_kind_a(int index)
{
    (this->*s_curling_bit_a_state_table[m_bit[index].drift_state])(index);
    (this->*s_curling_bit_state_table[m_bit[index].fall_state])(index);
}

void dScMgCurling_c::bit_b_state_drift_stop(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].vx > 0) {
        m_bit[index].vx -= FX32_CONST(0.0078125);
        if ((s16)m_bit[index].vx < 0)
            m_bit[index].vx = 0;
    } else if (m_bit[index].vx < 0) {
        m_bit[index].vx += FX32_CONST(0.0078125);
        if (m_bit[index].vx > 0)
            m_bit[index].vx = 0;
    } else {
        m_bit[index].drift_state = BIT_DRIFT_PAUSE;
    }
}

void dScMgCurling_c::bit_b_state_drift_left(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].hold_timer--;
        if ((s16)m_bit[index].hold_timer < 0)
            m_bit[index].hold_timer = 0;
        return;
    }
    if (m_bit[index].vx > -FX32_CONST(0.25)) {
        m_bit[index].vx -= FX32_CONST(0.0078125);
        if (m_bit[index].vx <= -FX32_CONST(0.25))
            m_bit[index].vx = FX32_CONST(0.25);
    }
    if (m_bit[index].drift_timer != 0) {
        m_bit[index].drift_timer--;
        if ((s16)m_bit[index].drift_timer < 0)
            m_bit[index].drift_timer = 0;
        return;
    }
    m_bit[index].drift_state = BIT_DRIFT_STOP;
}

void dScMgCurling_c::bit_b_state_drift_right(int index)
{
    m_bit[index].x += m_bit[index].vx;
    m_bit[index].y += m_bit[index].vy;
    if (m_bit[index].hold_timer != 0) {
        m_bit[index].hold_timer--;
        if ((s16)m_bit[index].hold_timer < 0)
            m_bit[index].hold_timer = 0;
        return;
    }
    if (m_bit[index].vx < FX32_CONST(0.25)) {
        m_bit[index].vx += FX32_CONST(0.0078125);
        if (m_bit[index].vx >= FX32_CONST(0.25))
            m_bit[index].vx = FX32_CONST(0.25);
    }
    if (m_bit[index].drift_timer != 0) {
        m_bit[index].drift_timer--;
        if ((s16)m_bit[index].drift_timer < 0)
            m_bit[index].drift_timer = 0;
        return;
    }
    m_bit[index].drift_state = BIT_DRIFT_STOP;
}

void dScMgCurling_c::bit_b_state_pause(int idx)
{
    if (m_bit[idx].hold_timer != 0) {
        m_bit[idx].hold_timer--;
        if ((s16)m_bit[idx].hold_timer < 0)
            m_bit[idx].hold_timer = 0;
        return;
    }
    m_bit[idx].vx = 0;
    m_bit[idx].vy = (CURL_RAND(CURLING_BIT_DRIFT_SPEED_RANGE) << 4) + FX32_CONST(0.375);
    m_bit[idx].drift_state = s_curling_bit_b_states[CURL_RAND(CURLING_BIT_NUM_DRIFT_STATES)];
    m_bit[idx].hold_timer = (u8)CURL_RAND(CURLING_BIT_HOLD_RANGE);
    m_bit[idx].drift_timer = (u8)(CURL_RAND(48) + 48);
}

void dScMgCurling_c::bit_run_kind_b(int idx)
{
    (this->*s_curling_bit_b_state_table[m_bit[idx].drift_state])(idx);
}

void dScMgCurling_c::bit_pick_kind(int idx)
{
    unsigned pick = CURL_RAND(8);
    int k = 0;
    if (pick == 5)
        k = 1;
    m_bit[idx].kind = s_curling_bit_kinds[k];
    m_bit[idx].drift_state = BIT_DRIFT_PAUSE;
}

void dScMgCurling_c::bit_update_all()
{
    int i;
    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        if (m_bit[i].active != 0) {
            (this->*s_curling_bit_kind_table[m_bit[i].kind])(i);
            if ((m_bit[i].y >> 12) >= CURLING_BIT_RESPAWN_Y) {
                m_bit[i].x = CURL_RAND(32) << 15;
                m_bit[i].y = -FX32_CONST(8);
                m_bit[i].drift_state = BIT_DRIFT_PAUSE;
                m_bit[i].kind = 0;
                m_bit[i].fall_state = BIT_FALL_START;
            }
        }
    }
}

void dScMgCurling_c::bit_init_all()
{
    int i;
    unsigned int v;

    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        m_bit[i].x = 0;
        m_bit[i].y = 0;
        m_bit[i].vx = 0;
        m_bit[i].vy = 0;
        m_bit[i].hold_timer = 0;
        m_bit[i].drift_timer = 0;
        m_bit[i].fall_timer = 0;
        m_bit[i].active = 0;
        m_bit[i].kind = 0;
        m_bit[i].drift_state = BIT_DRIFT_PAUSE;
        m_bit[i].fall_state = BIT_FALL_START;
        m_bit[i].visible = 0;
        m_bit[i].sprite_a = 0;
        m_bit[i].sprite_b = 1;
    }

    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        m_bit[i].x = CURL_RAND(32) << 15;
        m_bit[i].y = -FX32_CONST(8);
        m_bit[i].active = 1;
        m_bit[i].visible = 1;
        m_bit[i].kind = 0;
        m_bit[i].drift_state = BIT_DRIFT_PAUSE;

        m_bit[i].sprite_a = CURL_RAND(CURLING_BIT_NUM_SPRITES);

        v = m_bit[i].sprite_a + CURL_RAND(CURLING_BIT_NUM_SPRITES - 1) + 1;
        v = v & 0xff;
        if (v >= CURLING_BIT_NUM_SPRITES)
            v = (v - CURLING_BIT_NUM_SPRITES) & 0xff;
        m_bit[i].sprite_b = (char)v;

        m_bit[i].hold_timer
                = (short)(((i & CURLING_BIT_HOLD_GROUP_MASK) << 6) + CURL_RAND(CURLING_BIT_HOLD_JITTER));

        m_bit[i].x = CURL_RAND(32) << 15;

        m_bit[i].y = ((CURL_RAND(26) << 3) - 8) << 0xc;
        m_bit[i].hold_timer = 0;
    }
}

void dScMgCurling_c::popup_draw_all()
{
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (m_popup[i].shown != 0) {
            mg_draw_big_number(m_popup[i].x >> 12, m_popup[i].y >> 12, m_popup[i].points, -1, -1, 0, 0);
        }
    }
    if (m_round_over != 0) {
        int r = mg_get_submitted_score();
        mg_draw_number_rotated(CURLING_COUNT_X, CURLING_COUNT_Y, r, 1, 0, FX32_CONST(0.5), 0);
    }
}

void dScMgCurling_c::popup_update_all()
{
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (m_popup[i].live == 0)
            continue;
        if (m_popup[i].countdown == 0)
            continue;
        m_popup[i].countdown--;
        if (m_popup[i].countdown != 0)
            continue;
        m_popup[i].shown = 1;
        Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
    }
}

void dScMgCurling_c::score_stones()
{
    int slot = 0;
    int i, j;

    for (j = 0; j < CURLING_NUM_THROWS; j++) {
        if (m_popup[j].live == 0) {
            slot = j;
            break;
        }
    }

    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        int dx, dz, dist, top;

        if (m_stone[i].active == 0)
            continue;
        dx = m_stone[i].x - m_house_x;
        dz = m_stone[i].y - m_house_y;
        {
            int ax = dx >> 12;
            int az = dz >> 12;
            dist = CoreLib::sqrt((ax * ax + az * az));
        }
        m_popup[slot].live = 1;
        m_popup[slot].x = m_stone[i].x;
        m_popup[slot].y = m_stone[i].y + FX32_CONST(1);
        m_popup[slot].countdown = s_curling_score_delays[slot];
        if (dist <= CURLING_RING_BULLSEYE)
            m_popup[slot].points = CURLING_POINTS_BULLSEYE;
        else if (dist <= CURLING_RING_INNER)
            m_popup[slot].points = CURLING_POINTS_INNER;
        else if (dist <= CURLING_RING_MIDDLE)
            m_popup[slot].points = CURLING_POINTS_MIDDLE;
        else if (dist <= CURLING_RING_OUTER)
            m_popup[slot].points = CURLING_POINTS_OUTER;
        else
            m_popup[slot].points = 0;
        top = m_popup[slot].y >> 12;
        if (top >= -32 && top <= 8)
            m_popup[slot].y = -FX32_CONST(40);
        slot++;
    }
}

void dScMgCurling_c::draw_aim_marker()
{
    if (m_aim_shown == 0)
        return;
    int x = m_aim_x;
    int y = m_aim_y;
    mg_render_sprite_both(
            s_curling_aim_marker_sprites,
            (x >> 12) - CURLING_AIM_MARKER_ORIGIN_X,
            (y >> 12) - CURLING_AIM_MARKER_ORIGIN_Y,
            -1,
            0
    );
}

void dScMgCurling_c::aim_swing()
{
    u8 idx;
    int dx, oldx, oldy;
    int diff;
    u16 ang;

    idx = g_active_player_slot;
    if (g_touch_info[idx].held != 0) {
        int dy2, dy;

        u8 bx = g_touch_info[idx].x;
        u8 by = g_touch_info[idx].y;

        oldx = m_aim_x;
        oldy = m_aim_y;
        m_aim_x = (bx << 12) + m_grab_x;
        m_aim_y = m_grab_y + (by << 12);

        if (m_aim_y <= FX32_CONST(148))
            m_aim_y = FX32_CONST(148);
        if (m_aim_x <= FX32_CONST(32))
            m_aim_x = FX32_CONST(32);
        if (m_aim_x >= FX32_CONST(224))
            m_aim_x = FX32_CONST(224);
        if (m_aim_y >= FX32_CONST(184))
            m_aim_y = FX32_CONST(184);

        dx = (m_aim_x - oldx) >> 12;
        dy = (m_aim_y - oldy) >> 12;
        dy2 = dy * dy;

        if (CoreLib::sqrt((dx * dx + dy2)) <= 1) {
            m_aim_x = oldx;
            m_aim_y = oldy;
            return;
        }

        diff = (m_aim_y - m_aim_home_y) >> 12;
        if (m_swing_state == CURLING_SWING_READY) {
            play_bank2_at_screen_x(NCS_SE_MGT_CUR_TOUCH_BAR, m_aim_x);
            m_swing_state = CURLING_SWING_STROKE;
            m_last_swing_delta_y = (m_aim_y - m_aim_home_y) >> 12;
            m_aim_home_y = m_aim_y;
        } else if (m_swing_state == CURLING_SWING_REVERSED) {
            if (m_last_swing_delta_y * diff > 0) {
                if (diff < 0)
                    diff = -diff;
                if (diff >= CURLING_SWING_REVERSE_PX)
                    m_swing_state = CURLING_SWING_READY;
            } else {
                m_last_swing_delta_y = diff;
                m_aim_home_y = m_aim_y;
            }
        } else {
            if (m_last_swing_delta_y * diff < 0)
                m_swing_state = CURLING_SWING_REVERSED;
            m_last_swing_delta_y = (m_aim_y - m_aim_home_y) >> 12;
            m_aim_home_y = m_aim_y;
        }

        ang = m_swing_ang;
        dx >>= 1;
        m_swing_ang = CoreLib::atan2(dy, dx);
        {
            u16 a = m_swing_ang;
            if (a <= DEG(180) && a >= DEG(90))
                m_swing_ang = DEG(180);
            else if (a <= DEG(90))
                m_swing_ang = 0;
        }

        {
            int mag;
            m_swing_ang = (u16)((m_swing_ang + ang) >> 1);
            mag = CoreLib::sqrt((dx * dx + dy2)) * CURLING_SWING_SPEED_GAIN;
            mag = (mag << 12) >> 4;
            if (mag >= CURLING_MAX_SWING_SPEED)
                mag = CURLING_MAX_SWING_SPEED;
            if (mag > m_swing_speed)
                m_swing_speed = mag;
            {
                int cur = m_swing_speed;
                if (cur > mag) {
                    m_swing_speed = m_swing_speed - ((cur - mag) >> 1);
                }
            }
        }

        {
            int px = m_aim_x;
            int py = m_aim_y;
            int j = g_active_player_slot;
            u8 jx = g_touch_info[j].x;
            int ax = (px >> 12) - jx;
            u8 jy = g_touch_info[j].y;
            int ay = (py >> 12) - jy;
            m_grab_x = ax << 12;
            m_grab_y = ay << 12;
        }

        return;
    }

    m_stylus_held = 0;
    m_aim_shown = 1;
}

void dScMgCurling_c::aim_wait_touch()
{
    int idx;
    int touching = 0;
    int x;
    int y;
    idx = g_active_player_slot;
    if (g_touch_info[idx].held != 0) {
        if (g_touch_info[idx].edge != 0) {
            touching = 1;
        }
    }
    if (touching == 0) {
        return;
    }
    x = (m_aim_x >> 0xc) - g_touch_info[idx].x;
    y = (m_aim_y >> 0xc) - g_touch_info[idx].y;
    m_grab_x = x << 0xc;
    m_grab_y = y << 0xc;
    m_stylus_held = 1;
    m_swing_ang = DEG(270);
    if (m_swing_timer == 0) {
        play_bank2_at_screen_x(NCS_SE_MGS_TUKAMU, m_aim_x);
        m_swing_timer = CURLING_SWING_SOUND_FRAMES;
    }
    m_unused_drag_x = 0;
    m_unused_drag_y = 0;
    m_aim_home_x = m_aim_x + m_grab_x;
    m_aim_home_y = m_aim_y + m_grab_y;
    m_last_swing_delta_y = CURLING_NONE;
    m_swing_state = CURLING_SWING_READY;
}

void dScMgCurling_c::draw_stones_left()
{
    int x, y;
    int i;
    int remaining;
    int j;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (m_stone[i].active == 0)
            continue;
        if (m_stone[i].dealt == 0)
            continue;
        x = m_stone[i].x >> 12;
        y = m_stone[i].y >> 12;
        render_oam_both_screens(&s_curling_stone_left_sprite, x, y, -1, 1, 0);
        render_oam_both_screens(
                &s_curling_stone_left_shadow_sprite, x, y + CURLING_SHADOW_DY, -1, CURLING_SHADOW_PRIORITY, 0
        );
    }
    remaining = CURLING_NUM_THROWS - m_thrown;
    if (remaining < 0)
        remaining = 0;
    j = 0;
    if (remaining > 0) {
        for (; j < remaining; j++) {
            int slot_x = s_curling_stones_left_x[j];
            render_oam_both_screens(&s_curling_stone_left_sprite, slot_x, CURLING_LEFT_STONE_Y, -1, 1, 0);
            render_oam_both_screens(
                    &s_curling_stone_left_shadow_sprite,
                    slot_x,
                    CURLING_LEFT_SHADOW_Y,
                    -1,
                    CURLING_SHADOW_PRIORITY,
                    0
            );
        }
    }
}

void dScMgCurling_c::separate_stones(int stone_index)
{
    int hit_index;
    int next_index;
    int dx;
    int dy;
    int distance;
    u16 contact_angle;

    for (hit_index = 0; hit_index < CURLING_NUM_THROWS; hit_index++) {
        if (m_stone[hit_index].active == 0)
            continue;
        if (stone_index == hit_index)
            continue;
        dx = (m_stone[hit_index].x - m_stone[stone_index].x) >> 12;
        dy = (m_stone[hit_index].y - m_stone[stone_index].y) >> 12;
        distance = CoreLib::sqrt((dx * dx + dy * dy));
        contact_angle = CoreLib::atan2(dy, dx);
        if (distance > CURLING_STONE_DIAMETER)
            continue;
        {
            int contact_cos;
            int contact_sin;
            int separation_x;
            int separation_y;

            contact_cos = FX_CosIdx(contact_angle >> 4);
            separation_x = FX_MUL(contact_cos, CURLING_STONE_SEPARATION);
            m_stone[hit_index].x = m_stone[stone_index].x + (separation_x << 12);
            contact_sin = FX_SinIdx(contact_angle >> 4);
            separation_y = FX_MUL(contact_sin, CURLING_STONE_SEPARATION);
            m_stone[hit_index].y = m_stone[stone_index].y + (separation_y << 12);
            for (next_index = 0; next_index < CURLING_NUM_THROWS; next_index++) {
                int dx2;
                int dy2;
                int next_distance;
                u16 next_contact_angle;

                if (m_stone[next_index].active == 0)
                    continue;
                if (hit_index == next_index)
                    continue;
                dx2 = (m_stone[next_index].x - m_stone[hit_index].x) >> 12;
                dy2 = (m_stone[next_index].y - m_stone[hit_index].y) >> 12;
                next_distance = CoreLib::sqrt((dx2 * dx2 + dy2 * dy2));
                next_contact_angle = CoreLib::atan2(dy2, dx2);
                if (next_distance > CURLING_STONE_DIAMETER)
                    continue;
                {
                    int next_contact_cos;
                    int next_contact_sin;
                    int next_separation_x;
                    int next_separation_y;

                    next_contact_cos = FX_CosIdx(next_contact_angle >> 4);
                    next_separation_x = FX_MUL(next_contact_cos, CURLING_STONE_SEPARATION);
                    m_stone[next_index].x = m_stone[hit_index].x + (next_separation_x << 12);
                    next_contact_sin = FX_SinIdx(next_contact_angle >> 4);
                    next_separation_y = FX_MUL(next_contact_sin, CURLING_STONE_SEPARATION);
                    m_stone[next_index].y = m_stone[hit_index].y + (next_separation_y << 12);
                    play_bank2_at_screen_x(NCS_SE_MGT_CUR_KORA_CLASH, m_stone[stone_index].x);
                    return;
                }
            }
            return;
        }
    }
}

void dScMgCurling_c::resolve_stone_collision(int stone_index)
{
    int hit_index;
    int dx;
    int dy;

    for (hit_index = 0; hit_index < CURLING_NUM_THROWS; hit_index++) {
        if (m_stone[hit_index].active == 0)
            continue;
        if (stone_index == hit_index)
            continue;
        if (m_stone[hit_index].state == CURLING_STONE_WAIT_RELEASE)
            continue;
        if (m_stone[hit_index].state == CURLING_STONE_DRAG)
            continue;
        dx = (m_stone[hit_index].x - m_stone[stone_index].x) >> 12;
        dy = (m_stone[hit_index].y - m_stone[stone_index].y) >> 12;
        if (CoreLib::sqrt((dx * dx + dy * dy)) > CURLING_STONE_DIAMETER)
            continue;
        {
            u16* p_angle;
            s32* p_speed;
            u16* p_hit_angle;
            int moving_tangent;
            int angle_index;
            int contact_cos;
            int moving_velocity_y;
            int contact_sin;
            u16 contact_angle;
            int hit_tangent;
            int inverse_contact_cos;
            int hit_result_x;
            u16 relative_angle;
            int xi;
            int inverse_contact_sin;
            int moving_normal;
            int pixel_y;
            int moving_velocity_x;
            int hit_normal;
            int hit_velocity_x;
            int moving_result_y;
            int hit_result_y;
            int hit_velocity_y;

            dx = m_stone[stone_index].x - m_stone[hit_index].x;
            dy = m_stone[stone_index].y - m_stone[hit_index].y;
            contact_angle = CoreLib::atan2(dy, dx);
            relative_angle = -contact_angle;

            p_angle = &m_stone[stone_index].angle;
            p_speed = &m_stone[stone_index].speed;

            angle_index = (m_stone[stone_index].angle >> 4) * 2;
            moving_velocity_x = FX_MUL(FX_SinCosTable_[angle_index + 1], m_stone[stone_index].speed);
            moving_velocity_y = FX_MUL(FX_SinCosTable_[angle_index], m_stone[stone_index].speed);
            p_hit_angle = &m_stone[hit_index].angle;
            angle_index = (m_stone[hit_index].angle >> 4) * 2;
            hit_velocity_x = FX_MUL(FX_SinCosTable_[angle_index + 1], m_stone[hit_index].speed);
            hit_velocity_y = FX_MUL(FX_SinCosTable_[angle_index], m_stone[hit_index].speed);
            if (hit_velocity_y == 0)
                hit_velocity_y = moving_velocity_y >> 1;

            angle_index = (relative_angle >> 4) * 2;
            inverse_contact_sin = FX_SinCosTable_[angle_index];
            inverse_contact_cos = FX_SinCosTable_[angle_index + 1];
            relative_angle = -relative_angle;
            angle_index = (relative_angle >> 4) * 2;
            contact_sin = FX_SinCosTable_[angle_index];
            contact_cos = FX_SinCosTable_[angle_index + 1];

            moving_normal = FX_MUL(inverse_contact_cos, moving_velocity_x);
            moving_normal -= FX_MUL(inverse_contact_sin, moving_velocity_y);
            moving_tangent = FX_MUL(inverse_contact_sin, moving_velocity_x)
                    + FX_MUL(inverse_contact_cos, moving_velocity_y);
            hit_normal = FX_MUL(inverse_contact_cos, hit_velocity_x)
                    - FX_MUL(inverse_contact_sin, hit_velocity_y);
            hit_tangent = FX_MUL(inverse_contact_sin, hit_velocity_x)
                    + FX_MUL(inverse_contact_cos, hit_velocity_y);

            dx = FX_MUL(contact_cos, hit_normal) - FX_MUL(contact_sin, moving_tangent);
            moving_result_y = FX_MUL(contact_sin, hit_normal) + FX_MUL(contact_cos, moving_tangent);
            hit_result_x = FX_MUL(contact_cos, moving_normal) - FX_MUL(contact_sin, hit_tangent);
            hit_result_y = FX_MUL(contact_sin, moving_normal) + FX_MUL(contact_cos, hit_tangent);
            *p_angle = CoreLib::atan2(moving_result_y, dx);
            *p_speed = CoreLib::sqrt(((long long)dx * dx + (long long)moving_result_y * moving_result_y));

            m_stone[stone_index].x = m_stone[hit_index].x + FX_MUL(contact_cos, FX32_CONST(27));
            m_stone[stone_index].y = m_stone[hit_index].y + FX_MUL(contact_sin, FX32_CONST(27));
            xi = m_stone[stone_index].x >> 12;
            pixel_y = m_stone[stone_index].y >> 12;
            if (xi - CURLING_STONE_RADIUS < 0) {
                xi = m_stone[stone_index].x - FX32_CONST(12);
                m_stone[hit_index].x += xi;
                m_stone[stone_index].x = FX32_CONST(12);
            }
            if (xi + CURLING_STONE_RADIUS > CURLING_SHEET_W) {
                m_stone[hit_index].x += m_stone[stone_index].x - FX32_CONST(244);
                m_stone[stone_index].x = FX32_CONST(244);
            }
            if (pixel_y - CURLING_STONE_RADIUS < -CURLING_SHEET_TOP) {
                m_stone[hit_index].y += m_stone[stone_index].y + FX32_CONST(212);
                m_stone[stone_index].y = -FX32_CONST(212);
            }

            *p_hit_angle = CoreLib::atan2(hit_result_y, hit_result_x);
            m_stone[hit_index].speed = CoreLib::sqrt(
                    ((long long)hit_result_x * hit_result_x + (long long)hit_result_y * hit_result_y)
            );
            m_stone[stone_index].state = CURLING_STONE_SLIDE;
            m_stone[hit_index].state = CURLING_STONE_SLIDE;
            if (m_stone[hit_index].speed >= FX32_CONST(3.5)) {
                m_stone[hit_index].fast = 1;
            } else {
                m_stone[hit_index].fast = 0;
            }
            play_bank2_at_screen_x(NCS_SE_MGT_CUR_KORA_CLASH, m_stone[stone_index].x);
            return;
        }
    }
}

void dScMgCurling_c::set_stone_spin(int stone_index)
{
    int cosHeading = FX_CosIdx(m_stone[stone_index].angle >> 4);
    int speed = m_stone[stone_index].speed;
    m_stone[stone_index].spin = -FX_MUL(cosHeading, speed) >> 2;
}

void dScMgCurling_c::stone_drag(int stone_index)
{
    unsigned char player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held) {
        int stone_x_pixels, grab_x_pixels, grab_y_pixels;
        m_stone[stone_index].x = m_stone[stone_index].grab_x + (g_touch_info[player_slot].x << 12);
        stone_x_pixels = m_stone[stone_index].x >> 12;
        if (stone_x_pixels < CURLING_STONE_MIN_X)
            m_stone[stone_index].x = FX32_CONST(14);
        if (stone_x_pixels > CURLING_STONE_MAX_X)
            m_stone[stone_index].x = FX32_CONST(242);
        grab_x_pixels = (m_stone[stone_index].x >> 12) - g_touch_info[g_active_player_slot].x;
        grab_y_pixels = (m_stone[stone_index].y >> 12) - g_touch_info[player_slot].y;
        m_stone[stone_index].grab_x = grab_x_pixels << 12;
        m_stone[stone_index].grab_y = grab_y_pixels << 12;
    } else {
        int dx, dy;
        m_stone[stone_index].state = CURLING_STONE_WAIT_RELEASE;
        dx = (m_aim_x - m_stone[stone_index].x) >> 12;
        dy = (m_aim_y - m_stone[stone_index].y) >> 12;
        if (dx < -CURLING_GRAB_HALF_W)
            return;
        if (dx > CURLING_GRAB_HALF_W)
            return;
        if (dy < -CURLING_GRAB_HALF_H)
            return;
        if (dy <= CURLING_GRAB_HALF_H)
            m_aim_y = m_stone[stone_index].y + FX32_CONST(21);
    }
}

void dScMgCurling_c::stone_collide(int idx)
{
    resolve_stone_collision(idx);
}

void dScMgCurling_c::stone_slide_step(int stone_index)
{
    int zi;
    int x;
    int z;
    int xi;
    int v;
    int sbv;
    int i2;
    int s;
    int p;
    int w;
    int* pd;
    int cosAngle;
    int sinAngle;

    cosAngle = FX_CosIdx(m_stone[stone_index].angle >> 4);
    m_stone[stone_index].x += FX_MUL(cosAngle, m_stone[stone_index].speed);
    sinAngle = FX_SinIdx(m_stone[stone_index].angle >> 4);
    m_stone[stone_index].y += FX_MUL(sinAngle, m_stone[stone_index].speed);
    m_stone[stone_index].heading += (u16)m_stone[stone_index].spin;

    x = m_stone[stone_index].x;
    z = m_stone[stone_index].y;
    xi = x >> 12;
    zi = z >> 12;

    if (xi + CURLING_STONE_RADIUS >= CURLING_SHEET_W) {
        m_stone[stone_index].angle = DEG(180) - m_stone[stone_index].angle;
        m_stone[stone_index].x = FX32_CONST(244);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    } else if (xi - CURLING_STONE_RADIUS < 0) {
        m_stone[stone_index].angle = DEG(180) - m_stone[stone_index].angle;
        m_stone[stone_index].x = FX32_CONST(12);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    }

    if (zi + CURLING_STONE_RADIUS > CURLING_SHEET_BOTTOM) {
        m_stone[stone_index].angle = -m_stone[stone_index].angle;
        m_stone[stone_index].y = FX32_CONST(180);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    } else if (zi - CURLING_STONE_RADIUS < -CURLING_SHEET_TOP) {
        m_stone[stone_index].angle = -m_stone[stone_index].angle;
        m_stone[stone_index].y = -FX32_CONST(212);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    }

    zi = m_stone[stone_index].speed;
    v = zi >> 9;
    if (v <= CURLING_MIN_FRICTION)
        v = CURLING_MIN_FRICTION;
    for (i2 = 0, sbv = m_stone[stone_index].y >> 12; i2 < CURLING_NUM_THROWS; i2++) {
        if (sbv <= -(s_curling_slide_zone_edges[i2] + CURLING_SLIDE_MARGIN)) {
            s = FX_SinIdx(m_stone[stone_index].angle >> 4);
            if (s < 0) {
                v = zi >> s_curling_slide_shift_left[i2];
                if (v < s_curling_slide_min_left[i2])
                    v = s_curling_slide_min_left[i2];
            } else if (s > 0) {
                v = zi >> s_curling_slide_shift_right[i2];
                if (v < s_curling_slide_min_right[i2])
                    v = s_curling_slide_min_right[i2];
            }
            break;
        }
    }

    if (sbv > -CURLING_SLIDE_MARGIN) {
        s = FX_SinIdx(m_stone[stone_index].angle >> 4);
        if (s > 0) {
            v = zi >> 3;
            if (v <= CURLING_MIN_EDGE_FRICTION)
                v = CURLING_MIN_EDGE_FRICTION;
        }
    }

    m_stone[stone_index].speed -= v;
    pd = &m_stone[stone_index].speed;
    if (m_stone[stone_index].speed <= 0) {
        m_stone[stone_index].speed = 0;
        m_stone[stone_index].state = CURLING_STONE_COLLIDE;
    }

    resolve_stone_collision(stone_index);
    set_stone_spin(stone_index);

    v = *pd;
    w = -CURLING_GLIDE_PARAM_MAX
            - ((CURLING_GLIDE_SPEED_FULL - (v >> 8)) * -CURLING_GLIDE_PARAM_MAX) / CURLING_GLIDE_SPEED_FULL;
    p = v >> 7;
    if (p >= CURLING_MAX_VOLUME)
        p = CURLING_MAX_VOLUME;
    m_stone[stone_index].slide_snd = sound_keep_looping_with_track_params(
            m_stone[stone_index].slide_snd,
            NCS_SEQARC_SYSTEM,
            NCS_SE_MGT_CUR_KORA_GLIDE_LV,
            CURLING_GLIDE_TRACK,
            p,
            w,
            screen_x_to_pan(m_stone[stone_index].x),
            0
    );
}

void dScMgCurling_c::stone_wait_release(int idx)
{
    int v, w, vol;

    if (m_stylus_held != 1)
        return;

    v = (m_aim_x - m_stone[idx].x) >> 12;
    w = (m_aim_y - m_stone[idx].y) >> 12;
    if (v < -CURLING_GRAB_HALF_W)
        return;
    if (v > CURLING_GRAB_HALF_W)
        return;
    if (w < -CURLING_GRAB_HALF_H)
        return;
    if (w > CURLING_GRAB_HALF_H)
        return;

    m_stone[idx].state = CURLING_STONE_SLIDE;
    m_stone[idx].angle = m_swing_ang;
    m_stone[idx].speed = m_swing_speed;

    if (m_swing_ang < DEG(213.75) || m_swing_ang > DEG(326.25)) {
        if (m_swing_ang >= DEG(90) && m_swing_ang <= DEG(213.75)) {
            m_swing_ang = DEG(213.75);
        } else {
            m_swing_ang = DEG(326.25);
        }
        m_stone[idx].angle = m_swing_ang;
    }

    if (m_swing_speed >= FX32_CONST(3.5)) {
        m_stone[idx].fast = 1;
    } else {
        m_stone[idx].fast = 0;
    }

    m_next_stone = 1;
    m_stone_delay = 0;
    separate_stones(idx);

    vol = CURLING_MAX_VOLUME;
    if (m_stone[idx].fast == 0)
        vol = CURLING_HALF_VOLUME;
    play_bank2_with_track_params(
            NCS_SE_MGS_KORAAT, CURLING_HIT_TRACK, vol, 0, screen_x_to_pan(m_stone[idx].x)
    );
}

void dScMgCurling_c::bring_out_next_stone()
{
    if (m_next_stone == 0)
        return;
    if (m_stone_delay != 0) {
        m_stone_delay--;
        if ((short)m_stone_delay <= 0)
            m_stone_delay = 0;
        return;
    }
    m_next_stone = 0;
    {
        int idx = m_thrown;
        if (idx >= CURLING_NUM_THROWS)
            return;
        m_stone[idx].active = 1;
        m_stone[idx].dealt = 1;
        m_stone[idx].x = FX32_CONST(128);
        m_stone[idx].y = FX32_CONST(128);
        m_stone[idx].timer = 0;
        m_stone[idx].fast = 0;
    }
    if (m_thrown != 0)
        Audio::play_bank2_2_d(NCS_SE_MGS_RESET_BAR);
    m_thrown++;
    m_aim_x = FX32_CONST(128);
    m_aim_y = FX32_CONST(176);
    m_stylus_held = 0;
    m_aim_shown = 1;
}

void dScMgCurling_c::scene_idle()
{ }

void dScMgCurling_c::scene_end()
{
    int i;
    if (m_state_delay != 0) {
        m_state_delay--;
        if ((s16)m_state_delay <= 0)
            m_state_delay = 0;
        return;
    }
    if (mg_is_new_record() != 0) {
        m_round_over = 0;
        m_state = CURLING_SCENE_IDLE;
        mg_set_shared_state(MG_STATE_RESULTS);
    } else {
        m_state = CURLING_SCENE_IDLE;
        mg_set_shared_state(MG_STATE_RESULTS);
    }
    m_prompt_enabled = 0;
    m_aim_shown = 0;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        m_stone[i].dealt = 0;
    }
}

void dScMgCurling_c::scene_score()
{
    int i;
    int sum;

    popup_update_all();

    if (m_state_delay != 0) {
        m_state_delay--;
        if ((s16)m_state_delay <= 0)
            m_state_delay = 0;
        return;
    }

    m_state = CURLING_SCENE_PLAY;
    if (m_thrown >= CURLING_NUM_THROWS) {
        m_state = CURLING_SCENE_END;
        m_state_delay = CURLING_RESULT_DELAY;
        m_round_over = 1;
        sum = 0;
        Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
        for (i = 0; i < CURLING_NUM_THROWS; i++)
            sum += m_popup[i].points;
        mg_submit_score(sum);
    }

    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        m_popup[i].x = 0;
        m_popup[i].y = 0;
        m_popup[i].points = 0;
        m_popup[i].countdown = 0;
        m_popup[i].shown = 0;
        m_popup[i].live = 0;
    }

    bring_out_next_stone();
}

void dScMgCurling_c::scene_play()
{
    if (m_state_delay != 0) {
        m_state_delay--;
        return;
    }
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    if (m_swing_timer != 0) {
        m_swing_timer--;
    }
    (this->*s_curling_aim_table[m_stylus_held])();

    {
        int count = 0;
        int i = 0;
        for (; i < CURLING_NUM_THROWS; i++) {
            if (m_stone[i].active != 0) {
                m_stone[i].last_x = m_stone[i].x;
                m_stone[i].last_y = m_stone[i].y;
                if (m_stone[i].timer != 0)
                    m_stone[i].timer--;
                (this->*s_curling_stone_table[m_stone[i].state])(i);
                if (m_stone[i].state != CURLING_STONE_COLLIDE)
                    count++;
            }
        }
        if (count != 0)
            return;
    }
    m_state = CURLING_SCENE_SCORE;
    score_stones();
    m_state_delay = CURLING_SCORE_DELAY;
}

void dScMgCurling_c::scene_start_round()
{
    clear_stones();
    m_next_stone = 1;
    m_stone_delay = 0;
    bring_out_next_stone();
    m_state = CURLING_SCENE_PLAY;
}

void dScMgCurling_c::pick_house()
{
    int m;
    void* file;
    if (m_house == CURLING_NONE) {
        m_house = 0;
    } else {
        m = CURL_RAND(CURLING_NUM_HOUSES);
        if (m_house == m) {
            m += CURL_RAND(CURLING_NUM_HOUSES - 1) + 1;
            if (m >= CURLING_NUM_HOUSES)
                m -= CURLING_NUM_HOUSES;
        }
        m_house = m;
    }
    m_house_x = s_curling_house_spots[m_house * 2] << 12;
    m_house_y = (s_curling_house_spots[m_house * 2 + 1] - CURLING_SHEET_TOP) << 12;
    if (m_house == 0) {
        file = load_file(ASSET_D_2D_MG_BG_CURLING1_NSC_BIN);
    } else if (m_house == 1) {
        file = load_file(ASSET_D_2D_MG_BG_CURLING1_LEFT_NSC_BIN);
    } else if (m_house == CURLING_NUM_HOUSES - 1) {
        file = load_file(ASSET_D_2D_MG_BG_CURLING1_RIGHT_NSC_BIN);
    }
    GX_LoadBG2Scr(file, 0, CURLING_SCREEN_BYTES);
    deallocate(file);
}

void dScMgCurling_c::reset_house()
{
    m_house = CURLING_NONE;
}

void dScMgCurling_c::clear_stones()
{
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        m_stone[i].x = 0;
        m_stone[i].y = 0;
        m_stone[i].speed = 0;
        m_stone[i].last_x = 0;
        m_stone[i].last_y = 0;
        m_stone[i].slide_snd = 0;
        m_stone[i].spin = 0;
        m_stone[i].heading = 0;
        m_stone[i].angle = 0;
        m_stone[i].state = CURLING_STONE_WAIT_RELEASE;
        m_stone[i].active = 0;
        m_stone[i].dealt = 0;
    }
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        m_popup[i].x = 0;
        m_popup[i].y = 0;
        m_popup[i].points = 0;
        m_popup[i].countdown = 0;
        m_popup[i].live = 0;
        m_popup[i].shown = 0;
    }
    m_stone_delay = 0;
    m_thrown = 0;
    m_aim_x = 0;
    m_aim_y = 0;
    m_grab_x = 0;
    m_grab_y = 0;
    m_swing_speed = 0;
    m_swing_ang = 0;
    m_stylus_held = 0;
    m_aim_shown = 0;
    m_next_stone = 0;
    m_round_over = 0;
    m_state_delay = 0;
    m_unused_throw_word = 0;
    m_swing_timer = 0;
    mg_submit_score(0);
}

void dScMgCurling_c::start_round(int)
{
    m_state = CURLING_SCENE_START_ROUND;
    clear_stones();
    pick_house();
    G2_SetBlendAlpha(0, CURLING_BLEND_PLANE2_MAIN, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING_BLEND_PLANE2_SUB, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    m_top_record = mg_get_top_record();
}

s32 dScMgCurling_c::render()
{
    mg_draw_top_left_counter(mg_get_top_record());
    popup_draw_all();
    draw_stones_left();
    draw_aim_marker();
    bit_draw_all();
    return 1;
}

s32 dScMgCurling_c::behavior()
{
    int j = m_state;
    (this->*s_curling_scene_table[j])();
    bit_update_all();
    return 1;
}

s32 dScMgCurling_c::init_resources()
{
    void* a = ov004_load_file_by_path(&s_curling_mg_dir_path);
    void* b = ov004_load_file_by_path(&s_curling_bg_curling2_ncg_path);
    void* f;

    if (a == 0 || b == 0)
        return 0;

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(CURLING_BG2_PRIORITY);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x20000
    );
    decompress_lz16(a, G2_GetBG2CharPtr());

    f = load_file(ASSET_D_2D_MG_BG_CURLING1_NCL_BIN);
    GX_LoadBGPltt(f, CURLING_BG_PLTT_OFFSET, CURLING_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_CURLING1_NSC_BIN);
    GX_LoadBG2Scr(f, 0, CURLING_SCREEN_BYTES);
    deallocate(f);

    {
        void* c7 = load_file(ASSET_D_2D_MG_CURLING_NCG_BIN);
        void* c8 = load_file(ASSET_D_2D_MG_CURLING_NCL_BIN);
        decompress_lz16(c7, G2_GetOBJCharPtr());
        GX_LoadOBJPltt(c8, 0, CURLING_OBJ_PLTT_BYTES);

        g_sub_screen_layers |= DISPLAY_LAYER_BG2;
        G2S_SetBG2Priority(CURLING_BG2_PRIORITY);
        G2S_SetBG2ControlText(
                GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x14000
        );
        decompress_lz16(b, G2S_GetBG2CharPtr());

        f = load_file(ASSET_D_2D_MG_BG_CURLING2_NCL_BIN);
        GXS_LoadBGPltt(f, CURLING_BG_PLTT_OFFSET, CURLING_BG_PLTT_BYTES);
        deallocate(f);

        f = load_file(ASSET_D_2D_MG_BG_CURLING2_NSC_BIN);
        GXS_LoadBG2Scr(f, 0, CURLING_SCREEN_BYTES);
        deallocate(f);

        ov004_deallocate(a);
        ov004_deallocate(b);

        decompress_lz16(c7, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(c8, 0, CURLING_OBJ_PLTT_BYTES);
        deallocate(c7);
        deallocate(c8);
    }

    clear_stones();
    reset_house();
    pick_house();
    m_next_stone = 1;
    m_stone_delay = 0;
    bring_out_next_stone();
    bit_init_all();
    m_state = CURLING_SCENE_PLAY;
    mg_set_top_screen_y_offset(CURLING_TOP_SCREEN_Y_OFFSET);
    m_state_delay = CURLING_STATE_DELAY;
    m_run_during_fade = 1;
    G2_SetBlendAlpha(0, CURLING_BLEND_PLANE2_MAIN, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING_BLEND_PLANE2_SUB, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    m_top_record = mg_get_top_record();
    return 1;
}

void* d_sc_mg_curling_c_class_init()
{
    return new dScMgCurling_c;
}

BaseSpawnInfo<void> g_profile_mg_curling = { d_sc_mg_curling_c_class_init, 374, 374 };

PMF0 s_curling_scene_table[5] = {
    &dScMgCurling_c::scene_start_round, &dScMgCurling_c::scene_play, &dScMgCurling_c::scene_score,
    &dScMgCurling_c::scene_end,         &dScMgCurling_c::scene_idle,
};
PMF s_curling_stone_table[4] = {
    &dScMgCurling_c::stone_wait_release,
    &dScMgCurling_c::stone_slide_step,
    &dScMgCurling_c::stone_collide,
    &dScMgCurling_c::stone_drag,
};
PMF0 s_curling_aim_table[2] = {
    &dScMgCurling_c::aim_wait_touch,
    &dScMgCurling_c::aim_swing,
};
PMF s_curling_bit_kind_table[3] = {
    &dScMgCurling_c::bit_pick_kind,
    &dScMgCurling_c::bit_run_kind_b,
    &dScMgCurling_c::bit_run_kind_a,
};
PMF s_curling_bit_b_state_table[4] = {
    &dScMgCurling_c::bit_b_state_pause,
    &dScMgCurling_c::bit_b_state_drift_right,
    &dScMgCurling_c::bit_b_state_drift_left,
    &dScMgCurling_c::bit_b_state_drift_stop,
};
PMF s_curling_bit_a_state_table[4] = {
    &dScMgCurling_c::bit_a_state_pause,
    &dScMgCurling_c::bit_a_state_drift_right,
    &dScMgCurling_c::bit_a_state_drift_left,
    &dScMgCurling_c::bit_a_state_drift_stop,
};
PMF s_curling_bit_state_table[3] = {
    &dScMgCurling_c::bit_state_fall_start,
    &dScMgCurling_c::bit_state_fall_speed_up,
    &dScMgCurling_c::bit_state_fall_slow_down,
};
