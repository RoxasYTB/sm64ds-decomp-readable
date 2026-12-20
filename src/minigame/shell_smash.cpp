enum DScMgCurling2CAssetId {
    ASSET_D_2D_MG_BG_JOKYU_CURLING1_MATO_NSC_BIN = 0x0041,
    ASSET_D_2D_MG_BG_JOKYU_CURLING1_NSC_BIN = 0x0042,
    ASSET_D_2D_MG_BG_JOKYU_CURLING2_NSC_BIN = 0x0043,
    ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN = 0x0045,
    ASSET_D_2D_MG_CURLING_NCG_BIN = 0x00c7,
    ASSET_D_2D_MG_CURLING_NCL_BIN = 0x00c8
};

#define CURLING2_PIECE_Y_INDEX_DOWN   2
#define CURLING2_PIECE_Y_TARGET_RANGE 16
#define CURLING2_PIECE_HOLD_RANGE     0x40
#define CURLING2_PIECE_HOLD_MIN       0x60
#define CURLING2_PIECE_FAST_HOLD_RANGE 0x30
#define CURLING2_PIECE_FAST_HOLD_MIN  0x30
#define CURLING2_SWING_SPEED_GAIN     9
#define CURLING2_SHADOW_PRIORITY      2
#define CURLING2_GLIDE_PARAM_MAX      0xfa
#define CURLING2_GLIDE_SPEED_FULL     0xc0
#define CURLING2_GLIDE_TRACK          7
#define CURLING2_PIECE_RESEED_BASE    32
#define CURLING2_PIECE_RESEED_SPREAD  32
#define CURLING2_PIECE_Y_REST         0x100
#define CURLING2_PIECE_Y_STEP         0x10
#define CURLING2_PIECE_Y_TARGET_BASE  0x300
#define CURLING2_PIECE_X_SLOW_LIMIT   0x300
#define CURLING2_PIECE_X_SLOW_STEP    8
#define CURLING2_PIECE_X_FAST_LIMIT   0x400
#define CURLING2_PIECE_X_FAST_STEP    0x20
#define CURLING2_PIECE_X_SLOTS        32
#define CURLING2_PIECE_WRAP_Y         0xc8
#define CURLING2_VALUE_SCORE_STEP     10
#define CURLING2_VALUE_SCORE_PLAIN    100

#pragma defer_codegen off

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "minigame/shell_smash.h"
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
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"

#define CURLING2_NUM_THROWS      5
#define CURLING2_NUM_SEED_STONES 6
#define CURLING2_NONE            0xff
#define CURLING2_MAX_COMBO       0x17
#define CURLING2_VALUE_FRAMES    0x40
#define CURLING2_STATE_DELAY     64
#define CURLING2_MAX_VOLUME      0x7f
#define CURLING2_HALF_VOLUME     0x3f
#define CURLING2_VALUE_TARGET_COLOR 0x32
#define CURLING2_VALUE_GRAVITY   0x40
#define CURLING2_X_STILL         3
#define CURLING2_NUM_STEP_PICKS  2
#define CURLING2_PIECE_COUNTDOWN_RANGE 16
#define CURLING2_PIECE_NUM_SPRITES 5
#define CURLING2_NUM_MARKS       5
#define CURLING2_CURSOR_ORIGIN_X 32
#define CURLING2_CURSOR_ORIGIN_Y 8
#define CURLING2_SWING_REVERSE_PX 10
#define CURLING2_MAX_SWING_SPEED 0xc000
#define CURLING2_HIT_SOUND_COOLDOWN 6
#define CURLING2_SHADOW_DY       8
#define CURLING2_STONE_MIN_X     0xe
#define CURLING2_STONE_MAX_X     0xf2
#define CURLING2_MIN_FRICTION    0x1c
#define CURLING2_HIT_TRACK       5
#define CURLING2_SEED_Y_OFFSET   0x20
#define CURLING2_NUM_SCROLL_SETS 4
#define CURLING2_BG_PRIORITY     2

#define CURLING2_STONE_DIAMETER   0x18
#define CURLING2_STONE_SEPARATION 0x1a
#define CURLING2_STONE_RADIUS     0xc
#define CURLING2_SHEET_W          0x100
#define CURLING2_SHEET_TOP        0xe0
#define CURLING2_SHEET_BOTTOM     0xc0
#define CURLING2_GRAB_HALF_W      0x2e
#define CURLING2_GRAB_HALF_H      0x14

#define CURLING2_BG_CENTER        0x80
#define CURLING2_LEFT_STONE_X     0xd0
#define CURLING2_LEFT_LABEL_X     0xe8
#define CURLING2_LEFT_COUNT_X     0xf8
#define CURLING2_LEFT_STONE_Y     0xb4

#define CURLING2_BLEND_PLANE2_MAIN 0xd
#define CURLING2_BLEND_PLANE2_SUB  4
#define CURLING2_BLEND_EV1         2
#define CURLING2_BLEND_EV2         0x10
#define CURLING2_BG_PLTT_OFFSET    0x60
#define CURLING2_BG_PLTT_BYTES     0x1a0
#define CURLING2_SCREEN_BYTES      0x800
#define CURLING2_FILL_BYTES        0x1000
#define CURLING2_BG_FILL           0x4300
#define CURLING2_OBJ_PLTT_BYTES    0x100
#define CURLING2_TOP_SCREEN_Y_OFFSET 0x20

#define CURLING2_SWING_READY    0
#define CURLING2_SWING_REVERSED 1
#define CURLING2_SWING_STROKE   2

#define CURLING2_VALUE_OFF    0
#define CURLING2_VALUE_TARGET 1
#define CURLING2_VALUE_PLAIN  2
#define CURLING2_VALUE_COUNT  60
#define CURLING2_PIECE_COUNT  50

#define CURLING2_DRAG_BEGIN  0
#define CURLING2_DRAG_UPDATE 1

#define CURLING2_STONE_WAIT  0
#define CURLING2_STONE_SLIDE 1
#define CURLING2_STONE_REST  2
#define CURLING2_STONE_STEER 3

#define CURLING2_BEGIN_ROUND 0
#define CURLING2_PLAY        1
#define CURLING2_NEXT_THROW  2
#define CURLING2_END_ROUND   3
#define CURLING2_IDLE        4

typedef void (dScMgCurling2_c::*PMF)(int);
typedef void (dScMgCurling2_c::*PMF0)();
typedef void (dScMgCurling2_c::*PMF1)(int);

extern "C" {
extern int mg_get_submitted_score(void);
extern void mg_submit_score(int self);
extern int mg_is_new_record(void);
extern int mg_get_top_record(void);
extern void* ov004_load_file_by_path(const char* path);
extern void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, Mat2x2* matrix);
extern void mg_set_top_screen_y_offset(int a);
extern void mg_set_shared_state(s32 state);
extern void mg_draw_top_left_counter(int self);
extern void mg_draw_top_right_counter(int value, int digits);
extern void mg_draw_number(int x, int y, int val, int screen, int priority, int mode, int digit_set);
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern void play_bank2_at_screen_x(int id, int v);
struct OamEntry;
struct Mat2x2;
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern int get_game_language(void);
extern void set_bg2_offset(int a, int b);
extern void set_bg0_offset(int a, int b);
extern void decompress_lz16(const void* src, void* dst);
extern void* load_file(int handle);
extern void deallocate(void* p);
extern void ov004_deallocate(void* ptr);

extern void GX_LoadBG3Scr(void* pSrc, u32 offset, u32 sz_byte);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern const unsigned char s_curling2_step_x_picks[2] = { 1, 2 };
extern const unsigned char s_curling2_step_x_fast_picks[2] = { 1, 2 };
extern const int s_curling2_step_modes[2] = { 1, 2 };
extern const int s_curling2_seed_stone_x[6] = { 98, 128, 158, 113, 143, 128 };
extern const int s_curling2_seed_stone_y[6] = { 124, 124, 124, 96, 96, 68 };
extern const int s_curling2_scroll_x[8] = { 128, 128, 128, 0, 0, 256, 128, 256 };
extern const int s_curling2_scroll_y[8] = { 96, 96, 0, 96, 56, 56, 0, 96 };
extern OamEntry* s_curling_bit_sprites[];
extern OamEntry** s_curling2_counter_sprites[];
extern OamEntry s_curling2_cursor_sprites[];
extern char s_curling2_bg_jokyu_ncg_path;

extern PMF0 s_curling2_drag_table[];
extern PMF s_curling2_step_mode_table[];
extern PMF s_curling2_step_y_table[];
extern PMF s_curling2_step_x_fast_table[];
extern PMF1 s_curling2_stone_table[];
extern PMF s_curling2_step_x_table[];
extern PMF0 s_curling2_behavior_table[];
}

OamEntry s_curling2_stone_sprite = { 0x00f0, 0x81f0, 0x2000, 0x0000 };
OamEntry s_curling2_target_stone_sprite = { 0x00f0, 0x81f0, 0x4000, 0x0000 };
OamEntry s_curling2_stones_sprites = { 0x04f0, 0x81f0, 0x3404, 0x0000 };
extern int screen_x_to_pan(int a);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, s16 fade_frames
);
extern void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);

namespace CoreLib {
s16 atan2(s32, s32);
s32 sqrt(u64 value);
}
namespace Audio {
void play_bank2_2_d(unsigned int id);
}

dScMgCurling2_c::~dScMgCurling2_c()
{ }

void dScMgCurling2_c::draw_values()
{
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        unsigned char mode = m_value[i].mode;
        if (mode != CURLING2_VALUE_OFF) {
            int x = m_value[i].x >> 0xc;
            int y = m_value[i].y >> 0xc;
            int value = m_value[i].value;
            if (mode == CURLING2_VALUE_TARGET) {
                mg_draw_number(x, y, value, -1, -1, 0, 0);
            } else {
                mg_draw_number(x, y, value, -1, -1, 0, CURLING2_VALUE_TARGET_COLOR);
            }
        }
    }
}

void dScMgCurling2_c::age_values()
{
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        if (m_value[i].live != 0) {
            if (m_value[i].lifetime != 0) {
                m_value[i].lifetime -= 1;
                m_value[i].y += m_value[i].y_inc;
                m_value[i].y_inc -= CURLING2_VALUE_GRAVITY;
            } else {
                m_value[i].live = 0;
                m_value[i].mode = CURLING2_VALUE_OFF;
            }
        }
    }
}

void dScMgCurling2_c::spawn_value(int stone, int other)
{
    int i;
    int sx;
    int sy;

    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        if (m_value[i].live != 0)
            continue;

        sx = m_stone[stone].x + m_stone[other].x;
        sy = m_stone[stone].y + m_stone[other].y;

        m_value[i].live = 1;
        m_value[i].mode = CURLING2_VALUE_TARGET;
        m_value[i].x = sx >> 1;
        m_value[i].y = sy >> 1;
        m_value[i].lifetime = CURLING2_VALUE_FRAMES;
        m_value[i].x_inc = 0;
        m_value[i].y_inc = 0;

        if (m_stone[stone].target != 0 && m_stone[other].target != 0) {
            m_value[i].value = (combo + 1) * CURLING2_VALUE_SCORE_STEP;
        } else if (m_stone[stone].target != 0 || m_stone[other].target != 0) {
            m_value[i].value = (combo + 1) * CURLING2_VALUE_SCORE_STEP;
        } else {
            m_value[i].value = (combo + 1) * CURLING2_VALUE_SCORE_PLAIN;
            m_value[i].mode = CURLING2_VALUE_PLAIN;
        }

        combo++;
        if (combo >= CURLING2_MAX_COMBO)
            combo = CURLING2_MAX_COMBO;
        mg_submit_score(m_value[i].value + mg_get_submitted_score());
        return;
    }
}

void dScMgCurling2_c::clear_values()
{
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        m_value[i].live = 0;
        m_value[i].mode = CURLING2_VALUE_OFF;
    }
}

void dScMgCurling2_c::draw_pieces()
{
    int i;
    for (i = 0; i < CURLING2_PIECE_COUNT; i++) {
        if (m_piece[i].draw_enable) {
            int x = m_piece[i].x >> 0xc;
            int y = m_piece[i].y >> 0xc;
            mg_render_sub_sprite_mtx(s_curling_bit_sprites[m_piece[i].sprite0], x, y, 0);
            draw_oam_sprite(s_curling_bit_sprites[m_piece[i].sprite1], x, y, 0);
        }
    }
}

void dScMgCurling2_c::step_y_ramp_down(int entry)
{
    if (m_piece[entry].countdown3 != 0) {
        m_piece[entry].countdown3--;
        if ((s16)m_piece[entry].countdown3 < 0)
            m_piece[entry].countdown3 = 0;
    } else if (m_piece[entry].y_inc > CURLING2_PIECE_Y_REST) {
        m_piece[entry].y_inc -= CURLING2_PIECE_Y_STEP;
        if ((short)m_piece[entry].y_inc < CURLING2_PIECE_Y_REST)
            m_piece[entry].y_inc = CURLING2_PIECE_Y_REST;
    } else {
        m_piece[entry].y_index = 0;
    }
}

void dScMgCurling2_c::step_y_ramp_up(int entry)
{
    if (m_piece[entry].y_target > m_piece[entry].y_inc) {
        m_piece[entry].y_inc += CURLING2_PIECE_Y_STEP;
        if (m_piece[entry].y_target > m_piece[entry].y_inc)
            m_piece[entry].y_inc = m_piece[entry].y_target;
    }
    if (m_piece[entry].countdown3 != 0) {
        m_piece[entry].countdown3--;
        if ((s16)m_piece[entry].countdown3 < 0)
            m_piece[entry].countdown3 = 0;
    } else {
        m_piece[entry].y_index = CURLING2_PIECE_Y_INDEX_DOWN;
        m_piece[entry].countdown3 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
    }
}

void dScMgCurling2_c::step_y_restart(int entry)
{
    m_piece[entry].y_inc = 0;
    m_piece[entry].y_target = (MG_RAND(CURLING2_PIECE_Y_TARGET_RANGE) << 4) + CURLING2_PIECE_Y_TARGET_BASE;
    m_piece[entry].y_index = 1;
    m_piece[entry].countdown3 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::step_x_settle(int entry)
{
    m_piece[entry].x = m_piece[entry].x + m_piece[entry].x_inc;
    m_piece[entry].y = m_piece[entry].y + m_piece[entry].y_inc;
    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown2--;
        if ((s16)m_piece[entry].countdown2 < 0)
            m_piece[entry].countdown2 = 0;
        return;
    }
    if (m_piece[entry].x_inc > 0) {
        m_piece[entry].x_inc = m_piece[entry].x_inc - CURLING2_PIECE_X_SLOW_STEP;
        if ((s16)m_piece[entry].x_inc < 0)
            m_piece[entry].x_inc = 0;
        return;
    }
    if (m_piece[entry].x_inc < 0) {
        m_piece[entry].x_inc = m_piece[entry].x_inc + CURLING2_PIECE_X_SLOW_STEP;
        if (m_piece[entry].x_inc > 0)
            m_piece[entry].x_inc = 0;
        return;
    }
    m_piece[entry].x_index = 0;
}

void dScMgCurling2_c::step_x_push_neg(int entry)
{
    m_piece[entry].x = m_piece[entry].x + m_piece[entry].x_inc;
    m_piece[entry].y = m_piece[entry].y + m_piece[entry].y_inc;

    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }

    if (m_piece[entry].x_inc > -CURLING2_PIECE_X_SLOW_LIMIT) {
        m_piece[entry].x_inc -= CURLING2_PIECE_X_SLOW_STEP;
        if (m_piece[entry].x_inc <= -CURLING2_PIECE_X_SLOW_LIMIT)
            m_piece[entry].x_inc = CURLING2_PIECE_X_SLOW_LIMIT;
    }

    if (m_piece[entry].countdown2 != 0) {
        m_piece[entry].countdown2--;
        if ((s16)m_piece[entry].countdown2 < 0)
            m_piece[entry].countdown2 = 0;
        return;
    }

    m_piece[entry].x_index = CURLING2_X_STILL;
    m_piece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::step_x_push_pos(int entry)
{
    m_piece[entry].x += m_piece[entry].x_inc;
    m_piece[entry].y += m_piece[entry].y_inc;

    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }

    if (m_piece[entry].x_inc < CURLING2_PIECE_X_SLOW_LIMIT) {
        m_piece[entry].x_inc += CURLING2_PIECE_X_SLOW_STEP;
        if (m_piece[entry].x_inc >= CURLING2_PIECE_X_SLOW_LIMIT)
            m_piece[entry].x_inc = CURLING2_PIECE_X_SLOW_LIMIT;
    }

    if (m_piece[entry].countdown2 != 0) {
        m_piece[entry].countdown2--;
        if ((s16)m_piece[entry].countdown2 < 0)
            m_piece[entry].countdown2 = 0;
        return;
    }

    m_piece[entry].x_index = CURLING2_X_STILL;
    m_piece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::step_x_pick(int entry)
{
    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }
    m_piece[entry].x_inc = 0;
    m_piece[entry].x_index = s_curling2_step_x_picks[MG_RAND(CURLING2_NUM_STEP_PICKS)];
    m_piece[entry].countdown = (u8)MG_RAND(CURLING2_PIECE_COUNTDOWN_RANGE);
    m_piece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_HOLD_RANGE) + CURLING2_PIECE_HOLD_MIN);
}

void dScMgCurling2_c::step_x_and_y(int entry)
{
    unsigned char k0 = m_piece[entry].x_index;
    (this->*s_curling2_step_x_table[k0])(entry);
    unsigned char k1 = m_piece[entry].y_index;
    (this->*s_curling2_step_y_table[k1])(entry);
}

void dScMgCurling2_c::step_x_settle_fast(int entry)
{
    m_piece[entry].x += m_piece[entry].x_inc;
    m_piece[entry].y += m_piece[entry].y_inc;
    if (m_piece[entry].x_inc > 0) {
        m_piece[entry].x_inc -= CURLING2_PIECE_X_FAST_STEP;
        if ((short)m_piece[entry].x_inc < 0)
            m_piece[entry].x_inc = 0;
    } else if (m_piece[entry].x_inc < 0) {
        m_piece[entry].x_inc += CURLING2_PIECE_X_FAST_STEP;
        if (m_piece[entry].x_inc > 0)
            m_piece[entry].x_inc = 0;
    } else {
        m_piece[entry].x_index = 0;
    }
}

void dScMgCurling2_c::step_x_push_neg_fast(int entry)
{
    m_piece[entry].x = m_piece[entry].x + m_piece[entry].x_inc;
    m_piece[entry].y = m_piece[entry].y + m_piece[entry].y_inc;

    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }

    if (m_piece[entry].x_inc > -CURLING2_PIECE_X_FAST_LIMIT) {
        m_piece[entry].x_inc -= CURLING2_PIECE_X_FAST_STEP;
        if (m_piece[entry].x_inc <= -CURLING2_PIECE_X_FAST_LIMIT)
            m_piece[entry].x_inc = CURLING2_PIECE_X_FAST_LIMIT;
    }

    if (m_piece[entry].countdown2 != 0) {
        m_piece[entry].countdown2--;
        if ((s16)m_piece[entry].countdown2 < 0)
            m_piece[entry].countdown2 = 0;
        return;
    }

    m_piece[entry].x_index = CURLING2_X_STILL;
}

void dScMgCurling2_c::step_x_push_pos_fast(int entry)
{
    m_piece[entry].x += m_piece[entry].x_inc;
    m_piece[entry].y += m_piece[entry].y_inc;

    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }

    if (m_piece[entry].x_inc < CURLING2_PIECE_X_FAST_LIMIT) {
        m_piece[entry].x_inc += CURLING2_PIECE_X_FAST_STEP;
        if (m_piece[entry].x_inc >= CURLING2_PIECE_X_FAST_LIMIT)
            m_piece[entry].x_inc = CURLING2_PIECE_X_FAST_LIMIT;
    }

    if (m_piece[entry].countdown2 != 0) {
        m_piece[entry].countdown2--;
        if ((s16)m_piece[entry].countdown2 < 0)
            m_piece[entry].countdown2 = 0;
        return;
    }

    m_piece[entry].x_index = CURLING2_X_STILL;
}

void dScMgCurling2_c::step_x_pick_fast(int entry)
{
    if (m_piece[entry].countdown != 0) {
        m_piece[entry].countdown--;
        if ((s16)m_piece[entry].countdown < 0)
            m_piece[entry].countdown = 0;
        return;
    }
    m_piece[entry].x_inc = 0;
    m_piece[entry].y_inc = (MG_RAND(32) << 4) + 0x600;
    m_piece[entry].x_index = s_curling2_step_x_fast_picks[MG_RAND(CURLING2_NUM_STEP_PICKS)];
    m_piece[entry].countdown = (u8)MG_RAND(CURLING2_PIECE_COUNTDOWN_RANGE);
    m_piece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_FAST_HOLD_RANGE) + CURLING2_PIECE_FAST_HOLD_MIN);
}

void dScMgCurling2_c::step_x_only(int entry)
{
    unsigned char idx = m_piece[entry].x_index;
    (this->*s_curling2_step_x_fast_table[idx])(entry);
}

void dScMgCurling2_c::pick_step_mode(int entry)
{
    unsigned roll = MG_RAND(8);
    int pick = 0;
    if (roll == 5)
        pick = 1;
    m_piece[entry].mode_index = s_curling2_step_modes[pick];
    m_piece[entry].x_index = 0;
}

void dScMgCurling2_c::step_pieces()
{
    int i;
    for (i = 0; i < CURLING2_PIECE_COUNT; i++) {
        if (m_piece[i].update_enable != 0) {
            unsigned char idx = m_piece[i].mode_index;
            (this->*s_curling2_step_mode_table[idx])(i);
            if ((m_piece[i].y >> 0xc) >= CURLING2_PIECE_WRAP_Y) {
                m_piece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;
                m_piece[i].y = -FX32_CONST(8);
                m_piece[i].x_index = 0;
                m_piece[i].mode_index = 0;
                m_piece[i].y_index = 0;
            }
        }
    }
}

void dScMgCurling2_c::seed_pieces()
{
    int i;
    unsigned int v;

    i = 0;
    for (; i < CURLING2_PIECE_COUNT; i++) {
        m_piece[i].x = 0;
        m_piece[i].y = 0;
        m_piece[i].x_inc = 0;
        m_piece[i].y_inc = 0;
        m_piece[i].countdown = 0;
        m_piece[i].countdown2 = 0;
        m_piece[i].countdown3 = 0;
        m_piece[i].update_enable = 0;
        m_piece[i].mode_index = 0;
        m_piece[i].x_index = 0;
        m_piece[i].y_index = 0;
        m_piece[i].draw_enable = 0;
        m_piece[i].sprite0 = 0;
        m_piece[i].sprite1 = 1;
    }

    i = 0;
    for (; i < CURLING2_PIECE_COUNT; i++) {
        m_piece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;
        m_piece[i].y = -FX32_CONST(8);
        m_piece[i].update_enable = 1;
        m_piece[i].draw_enable = 1;
        m_piece[i].mode_index = 0;
        m_piece[i].x_index = 0;

        m_piece[i].sprite0 = MG_RAND(CURLING2_PIECE_NUM_SPRITES);

        v = m_piece[i].sprite0 + MG_RAND(CURLING2_PIECE_NUM_SPRITES - 1) + 1;
        v = v & 0xff;
        if (v >= CURLING2_PIECE_NUM_SPRITES)
            v = (v - CURLING2_PIECE_NUM_SPRITES) & 0xff;
        m_piece[i].sprite1 = v;

        m_piece[i].countdown = (((i & 7) << 6) + MG_RAND(0x30));

        m_piece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;

        m_piece[i].y = ((MG_RAND(0x1a) << 3) - 8) << 0xc;
        m_piece[i].countdown = 0;
    }
}

void dScMgCurling2_c::draw_marks()
{
    int i;

    mg_draw_top_right_counter(mg_get_submitted_score(), 6);
    for (i = 0; i < CURLING2_NUM_MARKS; i++) {
        if (m_mark[i].drawn)
            mg_draw_big_number(m_mark[i].x >> 12, m_mark[i].y >> 12, m_mark[i].value, -1, -1, 0, 0);
    }
}

void dScMgCurling2_c::age_marks()
{
    int i;

    for (i = 0; i < CURLING2_NUM_MARKS; i++) {
        if (m_mark[i].enable == 0)
            continue;
        if (m_mark[i].countdown == 0)
            continue;
        m_mark[i].countdown--;
        if (m_mark[i].countdown != 0)
            continue;
        m_mark[i].drawn = 1;
        Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
    }
}

void dScMgCurling2_c::draw_cursor()
{
    if (m_cursor_visible == 0)
        return;

    int x = m_drag_x;
    int y = m_drag_y;
    mg_render_sprite_both(
            s_curling2_cursor_sprites,
            (x >> 12) - CURLING2_CURSOR_ORIGIN_X,
            (y >> 12) - CURLING2_CURSOR_ORIGIN_Y,
            -1,
            0
    );
}

void dScMgCurling2_c::drag_update()
{
    u8 idx;
    int dx;
    int oldx;
    int oldy;
    int diff;
    u16 old_ang;
    int mag;

    idx = g_active_player_slot;
    if (g_touch_info[idx].held != 0) {
        int dy2;
        int dy;
        u8 bx = g_touch_info[idx].x;
        u8 by = g_touch_info[idx].y;

        oldx = m_drag_x;
        oldy = m_drag_y;
        m_drag_x = (bx << 12) + m_grab_offset_x;
        m_drag_y = m_grab_offset_y + (by << 12);
        if (m_drag_y <= FX32_CONST(148))
            m_drag_y = FX32_CONST(148);
        if (m_drag_x <= FX32_CONST(32))
            m_drag_x = FX32_CONST(32);
        if (m_drag_x >= FX32_CONST(224))
            m_drag_x = FX32_CONST(224);
        if (m_drag_y >= FX32_CONST(184))
            m_drag_y = FX32_CONST(184);
        dx = (m_drag_x - oldx) >> 12;
        dy = (m_drag_y - oldy) >> 12;
        dy2 = dy * dy;
        if (CoreLib::sqrt((dx * dx + dy2)) <= 1) {
            m_drag_x = oldx;
            m_drag_y = oldy;
            return;
        }
        diff = (m_drag_y - m_swing_reference_y) >> 12;
        if (m_swing_state == CURLING2_SWING_READY) {
            play_bank2_at_screen_x(NCS_SE_MGT_CUR_TOUCH_BAR, m_drag_x);
            m_swing_state = CURLING2_SWING_STROKE;
            m_last_swing_delta_y = (m_drag_y - m_swing_reference_y) >> 12;
            m_swing_reference_y = m_drag_y;
        } else if (m_swing_state == CURLING2_SWING_REVERSED) {
            if (m_last_swing_delta_y * diff > 0) {
                if (diff < 0)
                    diff = -diff;
                if (diff >= CURLING2_SWING_REVERSE_PX)
                    m_swing_state = CURLING2_SWING_READY;
            } else {
                m_last_swing_delta_y = diff;
                m_swing_reference_y = m_drag_y;
            }
        } else {
            if (m_last_swing_delta_y * diff < 0)
                m_swing_state = CURLING2_SWING_REVERSED;
            m_last_swing_delta_y = (m_drag_y - m_swing_reference_y) >> 12;
            m_swing_reference_y = m_drag_y;
        }
        old_ang = m_throw_angle;
        dx >>= 1;
        m_throw_angle = CoreLib::atan2(dy, dx);
        {
            u16 a = m_throw_angle;

            if (a <= DEG(180) && a >= DEG(90)) {
                m_throw_angle = DEG(180);
            } else if (a <= DEG(90)) {
                m_throw_angle = 0;
            }
        }
        m_throw_angle = (m_throw_angle + old_ang) >> 1;
        mag = CoreLib::sqrt((dx * dx + dy2)) * CURLING2_SWING_SPEED_GAIN;
        mag = (mag << 12) >> 4;
        if (mag >= CURLING2_MAX_SWING_SPEED)
            mag = CURLING2_MAX_SWING_SPEED;
        if (mag > m_throw_speed)
            m_throw_speed = mag;
        if (m_throw_speed > mag)
            m_throw_speed -= (m_throw_speed - mag) >> 1;
        {
            int j = g_active_player_slot;
            int ay = (m_drag_y >> 12) - g_touch_info[j].y;
            int ax = (m_drag_x >> 12) - g_touch_info[j].x;

            m_grab_offset_x = ax << 12;
            m_grab_offset_y = ay << 12;
        }
        return;
    }
    m_drag_state = CURLING2_DRAG_BEGIN;
    m_cursor_visible = 1;
}

void dScMgCurling2_c::drag_begin()
{
    int idx;
    int flag = 0;
    int x;
    int y;

    idx = g_active_player_slot;
    if (g_touch_info[idx].held != 0) {
        if (g_touch_info[idx].edge != 0)
            flag = 1;
    }
    if (flag == 0)
        return;

    x = (m_drag_x >> 0xc) - g_touch_info[idx].x;
    y = (m_drag_y >> 0xc) - g_touch_info[idx].y;

    m_grab_offset_x = x << 0xc;
    m_grab_offset_y = y << 0xc;
    m_drag_state = CURLING2_DRAG_UPDATE;
    m_throw_angle = DEG(270);

    if (snd_cooldown == 0) {
        play_bank2_at_screen_x(NCS_SE_MGS_TUKAMU, m_drag_x);
        snd_cooldown = CURLING2_HIT_SOUND_COOLDOWN;
    }

    m_unused_drag_x = 0;
    m_unused_drag_y = 0;
    m_grab_x = m_drag_x + m_grab_offset_x;
    m_swing_reference_y = m_drag_y + m_grab_offset_y;
    m_last_swing_delta_y = CURLING2_NONE;
    m_swing_state = CURLING2_SWING_READY;
}

void dScMgCurling2_c::draw_counter()
{
    int left;
    if (m_counter_visible == 0)
        return;
    left = CURLING2_NUM_THROWS - thrown;
    if (left < 0)
        left = 0;
    mg_render_sub_sprite_mtx(&s_curling2_stone_sprite, CURLING2_LEFT_STONE_X, CURLING2_LEFT_STONE_Y, 0);
    mg_render_sub_sprite_mtx(
            s_curling2_counter_sprites[get_game_language()][1],
            CURLING2_LEFT_LABEL_X,
            CURLING2_LEFT_STONE_Y,
            0
    );
    mg_draw_big_number(CURLING2_LEFT_COUNT_X, CURLING2_LEFT_STONE_Y, left, 0, 0, 0, 0);
}

void dScMgCurling2_c::draw_stones()
{
    int x, y;
    int i;

    for (i = 0; i < STONE_NUM; i++) {
        OamEntry* tex;
        if (m_stone[i].active == 0)
            continue;
        if (m_stone[i].visible == 0)
            continue;
        x = m_stone[i].x >> 12;
        y = m_stone[i].y >> 12;
        if (m_stone[i].target != 0)
            tex = &s_curling2_target_stone_sprite;
        else
            tex = &s_curling2_stone_sprite;
        render_oam_both_screens(tex, x, y, -1, 1, 0);
        render_oam_both_screens(
                &s_curling2_stones_sprites, x, y + CURLING2_SHADOW_DY, -1, CURLING2_SHADOW_PRIORITY, 0
        );
    }
}

void dScMgCurling2_c::separate_stones(int stone_index)
{
    int hit_index;
    int next_index;
    int dx;
    int dy;
    int distance;
    u16 contact_angle;

    for (hit_index = 0; hit_index < STONE_NUM; hit_index++) {
        if (m_stone[hit_index].active == 0)
            continue;
        if (stone_index == hit_index)
            continue;
        dx = (m_stone[hit_index].x - m_stone[stone_index].x) >> 12;
        dy = (m_stone[hit_index].y - m_stone[stone_index].y) >> 12;
        distance = CoreLib::sqrt((dx * dx + dy * dy));
        contact_angle = CoreLib::atan2(dy, dx);
        if (distance > CURLING2_STONE_DIAMETER)
            continue;
        {
            int contact_cos;
            int contact_sin;
            int separation_x;
            int separation_y;

            contact_cos = FX_CosIdx(contact_angle >> 4);
            separation_x = FX_MUL(contact_cos, CURLING2_STONE_SEPARATION);
            m_stone[hit_index].x = m_stone[stone_index].x + (separation_x << 12);
            contact_sin = FX_SinIdx(contact_angle >> 4);
            separation_y = FX_MUL(contact_sin, CURLING2_STONE_SEPARATION);
            m_stone[hit_index].y = m_stone[stone_index].y + (separation_y << 12);
            for (next_index = 0; next_index < STONE_NUM; next_index++) {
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
                if (next_distance > CURLING2_STONE_DIAMETER)
                    continue;
                {
                    int next_contact_cos;
                    int next_contact_sin;
                    int next_separation_x;
                    int next_separation_y;

                    next_contact_cos = FX_CosIdx(next_contact_angle >> 4);
                    next_separation_x = FX_MUL(next_contact_cos, CURLING2_STONE_SEPARATION);
                    m_stone[next_index].x = m_stone[hit_index].x + (next_separation_x << 12);
                    next_contact_sin = FX_SinIdx(next_contact_angle >> 4);
                    next_separation_y = FX_MUL(next_contact_sin, CURLING2_STONE_SEPARATION);
                    m_stone[next_index].y = m_stone[hit_index].y + (next_separation_y << 12);
                    play_bank2_at_screen_x(NCS_SE_MGT_CUR_KORA_CLASH, m_stone[stone_index].x);
                    spawn_value(stone_index, hit_index);
                    return;
                }
            }
            return;
        }
    }
}

void dScMgCurling2_c::resolve_stone_collision(int stone_index)
{
    long long wide_contact_sin;
    long long wide_contact_cos;
    int hit_index;
    int dx;
    int dy;

    for (hit_index = 0; hit_index < STONE_NUM; hit_index++) {
        if (m_stone[hit_index].active == 0)
            continue;
        if (stone_index == hit_index)
            continue;
        if (m_stone[hit_index].state == CURLING2_STONE_WAIT)
            continue;
        if (m_stone[hit_index].state == CURLING2_STONE_STEER)
            continue;
        dy = m_stone[hit_index].y;
        dx = m_stone[hit_index].x - m_stone[stone_index].x;
        dy -= m_stone[stone_index].y;
        if ((CoreLib::sqrt(((long long)dx * dx + (long long)dy * dy)) >> 12) >= CURLING2_STONE_DIAMETER)
            continue;
        {
            int hit_velocity_x;
            int hit_velocity_y;
            u16 contact_angle;
            u16 relative_angle;
            int relative_angle_index;
            int relative_cos;
            int relative_sin;
            int contact_sin;
            int contact_cos;
            int moving_normal;
            int moving_tangent;
            int hit_normal;
            int hit_tangent;
            int pixel_y;
            int xi;
            int* p_hit_x;
            int* p_x;
            int* p_hit_y;

            dx = m_stone[hit_index].x - m_stone[stone_index].x;
            dy = m_stone[hit_index].y - m_stone[stone_index].y;
            p_hit_x = &m_stone[hit_index].x;
            p_x = &m_stone[stone_index].x;
            p_hit_y = &m_stone[hit_index].y;
            contact_angle = CoreLib::atan2(dy, dx);
            u16& hit_angle = m_stone[hit_index].angle;
            relative_angle = m_stone[stone_index].angle - contact_angle;
            relative_angle_index = (relative_angle >> 4) * 2;
            relative_cos = FX_SinCosTable_[relative_angle_index + 1];
            relative_sin = FX_SinCosTable_[relative_angle_index];
            moving_normal = FX_MUL(relative_cos, m_stone[stone_index].speed);
            moving_tangent = FX_MUL(relative_sin, m_stone[stone_index].speed);
            relative_angle = m_stone[hit_index].angle - contact_angle;
            relative_angle_index = (relative_angle >> 4) * 2;
            relative_cos = FX_SinCosTable_[relative_angle_index + 1];
            relative_sin = FX_SinCosTable_[relative_angle_index];
            hit_normal = FX_MUL(relative_cos, m_stone[hit_index].speed);
            contact_sin = FX_SinIdx(contact_angle >> 4);
            contact_cos = FX_CosIdx(contact_angle >> 4);
            hit_tangent = FX_MUL(relative_sin, m_stone[hit_index].speed);
            wide_contact_cos = (long long)contact_cos;
            dy = (int)((wide_contact_cos * hit_normal + FX32_CONST(0.5)) >> 12)
                    - FX_MUL(contact_sin, moving_tangent);
            wide_contact_sin = (long long)contact_sin;
            dx = (int)((wide_contact_sin * hit_normal + FX32_CONST(0.5)) >> 12)
                    + FX_MUL(contact_cos, moving_tangent);
            hit_velocity_x = FX_MUL(contact_cos, moving_normal) - FX_MUL(contact_sin, hit_tangent);
            hit_velocity_y = (int)((wide_contact_sin * moving_normal + FX32_CONST(0.5)) >> 12)
                    + FX_MUL(contact_cos, hit_tangent);
            m_stone[stone_index].angle = CoreLib::atan2(dx, dy);
            m_stone[stone_index].speed = CoreLib ::sqrt(((long long)dy * dy + (long long)dx * dx));
            m_stone[stone_index].x = m_stone[hit_index].x - FX_MUL(contact_cos, FX32_CONST(27));
            m_stone[stone_index].y = m_stone[hit_index].y
                    - (int)((wide_contact_sin * FX32_CONST(27) + FX32_CONST(0.5)) >> 12);
            xi = m_stone[stone_index].x >> 12;
            pixel_y = m_stone[stone_index].y >> 12;
            if (xi - CURLING2_STONE_RADIUS < 0) {
                xi = m_stone[stone_index].x - FX32_CONST(12);
                *p_hit_x += xi;
                m_stone[stone_index].x = FX32_CONST(12);
            }
            if (xi + CURLING2_STONE_RADIUS > CURLING2_SHEET_W) {
                *p_hit_x += m_stone[stone_index].x - FX32_CONST(244);
                m_stone[stone_index].x = FX32_CONST(244);
            }
            if (pixel_y - CURLING2_STONE_RADIUS < -CURLING2_SHEET_TOP) {
                m_stone[stone_index].y = -FX32_CONST(212);
                *p_hit_y = m_stone[stone_index].y + FX32_CONST(24);
            }
            hit_angle = CoreLib::atan2(hit_velocity_y, hit_velocity_x);
            m_stone[hit_index].speed = CoreLib::sqrt(
                    ((long long)hit_velocity_x * hit_velocity_x + (long long)hit_velocity_y * hit_velocity_y)
            );
            m_stone[stone_index].state = CURLING2_STONE_SLIDE;
            m_stone[hit_index].state = CURLING2_STONE_SLIDE;
            if (m_stone[hit_index].speed >= FX32_CONST(3.5)) {
                m_stone[hit_index].fast = 1;
            } else {
                m_stone[hit_index].fast = 0;
            }
            play_bank2_at_screen_x(NCS_SE_MGT_CUR_KORA_CLASH, *p_x);
            spawn_value(stone_index, hit_index);
            return;
        }
    }
}

void dScMgCurling2_c::stone_spin(int stone_index)
{
    int cosHeading = FX_CosIdx(m_stone[stone_index].angle >> 4);
    int speed = m_stone[stone_index].speed;
    m_stone[stone_index].spin_vel = -FX_MUL(cosHeading, speed) >> 2;
}

void dScMgCurling2_c::stone_steer(int stone_index)
{
    u8 player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held != 0) {
        int grab_x = m_stone[stone_index].grab_x;
        m_stone[stone_index].x = grab_x + (g_touch_info[player_slot].x << 12);
        int stone_x_pixels = m_stone[stone_index].x >> 12;
        if (stone_x_pixels < CURLING2_STONE_MIN_X)
            m_stone[stone_index].x = FX32_CONST(14);
        if (stone_x_pixels > CURLING2_STONE_MAX_X)
            m_stone[stone_index].x = FX32_CONST(242);
        int stone_x = m_stone[stone_index].x >> 12;
        int grab_x_pixels = stone_x - g_touch_info[player_slot].x;
        int stone_y = m_stone[stone_index].y >> 12;
        int grab_y_pixels = stone_y - g_touch_info[player_slot].y;
        m_stone[stone_index].grab_x = grab_x_pixels << 12;
        m_stone[stone_index].grab_y = grab_y_pixels << 12;
    } else {
        m_stone[stone_index].state = CURLING2_STONE_WAIT;
        int dx = (m_drag_x - m_stone[stone_index].x) >> 12;
        int stone_y = m_stone[stone_index].y;
        int dy = (m_drag_y - stone_y) >> 12;
        if (dx < -CURLING2_GRAB_HALF_W)
            return;
        if (dx > CURLING2_GRAB_HALF_W)
            return;
        if (dy < -CURLING2_GRAB_HALF_H)
            return;
        if (dy > CURLING2_GRAB_HALF_H)
            return;
        m_drag_y = stone_y + FX32_CONST(21);
    }
}

void dScMgCurling2_c::stone_rest(int i)
{
    resolve_stone_collision(i);
}

void dScMgCurling2_c::slide_stone(int stone_index)
{
    int zi;
    int x;
    int z;
    int xi;
    int v;
    int p;
    int w;
    int* pd;
    int cosAngle;
    int sinAngle;

    cosAngle = FX_CosIdx(m_stone[stone_index].angle >> 4);
    m_stone[stone_index].x += FX_MUL(cosAngle, m_stone[stone_index].speed);
    sinAngle = FX_SinIdx(m_stone[stone_index].angle >> 4);
    m_stone[stone_index].y += FX_MUL(sinAngle, m_stone[stone_index].speed);
    m_stone[stone_index].spin_angle += m_stone[stone_index].spin_vel;

    x = m_stone[stone_index].x;
    z = m_stone[stone_index].y;
    xi = x >> 12;
    zi = z >> 12;

    if (xi + CURLING2_STONE_RADIUS >= CURLING2_SHEET_W) {
        m_stone[stone_index].angle = DEG(180) - m_stone[stone_index].angle;
        m_stone[stone_index].x = FX32_CONST(244);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    } else if (xi - CURLING2_STONE_RADIUS < 0) {
        m_stone[stone_index].angle = DEG(180) - m_stone[stone_index].angle;
        m_stone[stone_index].x = FX32_CONST(12);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    }

    if (zi + CURLING2_STONE_RADIUS > CURLING2_SHEET_BOTTOM) {
        m_stone[stone_index].angle = -m_stone[stone_index].angle;
        m_stone[stone_index].y = FX32_CONST(180);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    } else if (zi - CURLING2_STONE_RADIUS < -CURLING2_SHEET_TOP) {
        m_stone[stone_index].angle = -m_stone[stone_index].angle;
        m_stone[stone_index].y = -FX32_CONST(212);
        play_bank2_at_screen_x(NCS_SE_MGS_KORHIT, m_stone[stone_index].x);
    }

    zi = m_stone[stone_index].speed;
    v = zi >> 9;
    if (v <= CURLING2_MIN_FRICTION)
        v = CURLING2_MIN_FRICTION;

    m_stone[stone_index].speed -= v;
    pd = &m_stone[stone_index].speed;
    if (m_stone[stone_index].speed <= 0) {
        m_stone[stone_index].speed = 0;
        m_stone[stone_index].state = CURLING2_STONE_REST;
    }

    resolve_stone_collision(stone_index);
    stone_spin(stone_index);

    v = *pd;
    w = -CURLING2_GLIDE_PARAM_MAX
            - ((CURLING2_GLIDE_SPEED_FULL - (v >> 8)) * -CURLING2_GLIDE_PARAM_MAX)
                    / CURLING2_GLIDE_SPEED_FULL;
    p = v >> 7;
    if (p >= CURLING2_MAX_VOLUME)
        p = CURLING2_MAX_VOLUME;
    m_stone[stone_index].snd = sound_keep_looping_with_track_params(
            m_stone[stone_index].snd,
            NCS_SEQARC_SYSTEM,
            NCS_SE_MGT_CUR_KORA_GLIDE_LV,
            CURLING2_GLIDE_TRACK,
            p,
            w,
            screen_x_to_pan(m_stone[stone_index].x),
            0
    );
}

void dScMgCurling2_c::stone_wait(int idx)
{
    if (m_drag_state != CURLING2_DRAG_UPDATE)
        return;

    int v = (m_drag_x - m_stone[idx].x) >> 12;
    int w = (m_drag_y - m_stone[idx].y) >> 12;
    if (v < -CURLING2_GRAB_HALF_W)
        return;
    if (v > CURLING2_GRAB_HALF_W)
        return;
    if (w < -CURLING2_GRAB_HALF_H)
        return;
    if (w > CURLING2_GRAB_HALF_H)
        return;

    m_stone[idx].state = CURLING2_STONE_SLIDE;
    m_stone[idx].angle = m_throw_angle;
    m_stone[idx].speed = m_throw_speed;

    if (m_throw_angle < DEG(213.75) || m_throw_angle > DEG(326.25)) {
        if (m_throw_angle >= DEG(90) && m_throw_angle <= DEG(213.75)) {
            m_throw_angle = DEG(213.75);
        } else {
            m_throw_angle = DEG(326.25);
        }
        m_stone[idx].angle = m_throw_angle;
    }

    if (m_throw_speed >= FX32_CONST(3.5)) {
        m_stone[idx].fast = 1;
    } else {
        m_stone[idx].fast = 0;
    }

    spawning = 1;
    m_spawn_timer = 0;
    combo = 0;
    m_unused_stone_flag_a = 0;
    m_unused_stone_flag_b = 0;
    separate_stones(idx);

    int vol = CURLING2_MAX_VOLUME;
    if (m_stone[idx].fast == 0)
        vol = CURLING2_HALF_VOLUME;
    play_bank2_with_track_params(
            NCS_SE_MGS_KORAAT, CURLING2_HIT_TRACK, vol, 0, screen_x_to_pan(m_stone[idx].x)
    );
}

void dScMgCurling2_c::next_stone()
{
    if (spawning == 0)
        return;
    if (m_spawn_timer != 0) {
        m_spawn_timer--;
        if ((s16)m_spawn_timer <= 0) {
            m_spawn_timer = 0;
        }
        return;
    }
    spawning = 0;
    {
        int n = thrown;
        if (n >= CURLING2_NUM_THROWS)
            return;
        m_stone[n].active = 1;
        m_stone[n].visible = 1;
        m_stone[n].x = FX32_CONST(128);
        m_stone[n].y = FX32_CONST(128);
        m_stone[n].timer = 0;
        m_stone[n].fast = 0;
        m_stone[n].state = CURLING2_STONE_WAIT;
        m_stone[n].target = 0;
        m_stone[n].unused_flag = 0;
        if (thrown == 0) {
            seed_stones();
        } else {
            Audio::play_bank2_2_d(NCS_SE_MGS_RESET_BAR);
        }
        thrown += 1;
        m_drag_x = FX32_CONST(128);
        m_drag_y = FX32_CONST(176);
        m_drag_state = CURLING2_DRAG_BEGIN;
        m_cursor_visible = 1;
        clear_stone_flags();
    }
}

void dScMgCurling2_c::seed_stones()
{
    int i;
    for (i = 0; i < CURLING2_NUM_SEED_STONES; i++) {
        m_stone[i + CURLING2_NUM_THROWS].active = 1;
        m_stone[i + CURLING2_NUM_THROWS].visible = 1;
        m_stone[i + CURLING2_NUM_THROWS].x = s_curling2_seed_stone_x[i] << 0xc;
        m_stone[i + CURLING2_NUM_THROWS].y = (-(s_curling2_seed_stone_y[i] + CURLING2_SEED_Y_OFFSET)) << 12;
        m_stone[i + CURLING2_NUM_THROWS].state = CURLING2_STONE_REST;
        m_stone[i + CURLING2_NUM_THROWS].speed = 0;
        m_stone[i + CURLING2_NUM_THROWS].target = 1;
    }
}

void dScMgCurling2_c::clear_stone_flags()
{
    int i;
    for (i = 0; i < STONE_NUM; i++) {
        m_stone[i].unused_flag = 0;
    }
}

void dScMgCurling2_c::idle()
{ }

void dScMgCurling2_c::end_round()
{
    int i;
    if (m_state_timer != 0) {
        m_state_timer -= 1;
        if ((s16)m_state_timer <= 0)
            m_state_timer = 0;
        return;
    }

    if (mg_is_new_record() != 0) {
        game_over = 0;
        m_state = CURLING2_IDLE;
        mg_set_shared_state(MG_STATE_RESULTS);
    } else {
        m_state = CURLING2_IDLE;
        mg_set_shared_state(MG_STATE_RESULTS);
    }
    m_prompt_enabled = 0;
    m_cursor_visible = 0;
    for (i = 0; i < STONE_NUM; i++) {
        m_stone[i].visible = 0;
    }
    m_counter_visible = 0;
}

void dScMgCurling2_c::next_throw()
{
    int i;
    age_marks();
    if (m_state_timer != 0) {
        m_state_timer -= 1;
        if ((s16)m_state_timer <= 0)
            m_state_timer = 0;
        return;
    }
    m_state = CURLING2_PLAY;
    if (thrown >= CURLING2_NUM_THROWS) {
        m_state = CURLING2_END_ROUND;
        m_state_timer = CURLING2_STATE_DELAY;
        game_over = 1;
        Audio::play_bank2_2_d(NCS_SE_MGS_END_WHIST);
    }
    for (i = 0; i < CURLING2_NUM_THROWS; i++) {
        m_mark[i].x = 0;
        m_mark[i].y = 0;
        m_mark[i].value = 0;
        m_mark[i].countdown = 0;
        m_mark[i].drawn = 0;
        m_mark[i].enable = 0;
    }
    next_stone();
}

void dScMgCurling2_c::run_throw()
{
    if (m_state_timer != 0) {
        m_state_timer--;
        return;
    }
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    if (snd_cooldown != 0)
        snd_cooldown--;
    (this->*s_curling2_drag_table[m_drag_state])();

    {
        int count = 0;
        int i = 0;
        for (; i < STONE_NUM; i++) {
            if (m_stone[i].active != 0) {
                m_stone[i].prev_x = m_stone[i].x;
                m_stone[i].prev_y = m_stone[i].y;
                if (m_stone[i].timer != 0)
                    m_stone[i].timer--;
                (this->*s_curling2_stone_table[m_stone[i].state])(i);
                if (m_stone[i].state != CURLING2_STONE_REST)
                    count++;
            }
        }
        if (count != 0)
            return;
    }
    m_state = CURLING2_NEXT_THROW;
    m_state_timer = CURLING2_STATE_DELAY;
}

void dScMgCurling2_c::begin_round()
{
    reset_game();
    spawning = 1;
    m_spawn_timer = 0;
    m_counter_visible = 1;
    next_stone();
    m_state = CURLING2_PLAY;
}

void dScMgCurling2_c::scroll()
{
    int idx;

    if (scroll_idx == CURLING2_NONE) {
        scroll_idx = 0;
    } else {
        idx = MG_RAND(CURLING2_NUM_SCROLL_SETS);
        if (scroll_idx == idx) {
            idx += MG_RAND(CURLING2_NUM_SCROLL_SETS - 1) + 1;
            if (idx >= CURLING2_NUM_SCROLL_SETS)
                idx -= CURLING2_NUM_SCROLL_SETS;
        }
        scroll_idx = idx;
    }

    bg2x = s_curling2_scroll_x[scroll_idx * 2];
    bg2y = s_curling2_scroll_y[scroll_idx * 2];
    bg0x = s_curling2_scroll_x[scroll_idx * 2 + 1];
    bg0y = s_curling2_scroll_y[scroll_idx * 2 + 1];

    set_bg2_offset(CURLING2_BG_CENTER - bg2x, CURLING2_BG_CENTER - bg2y);

    if (scroll_idx == 0) {
        g_main_screen_layers &= ~DISPLAY_LAYER_BG0;
        return;
    }
    set_bg0_offset(CURLING2_BG_CENTER - bg0x, CURLING2_BG_CENTER - bg0y);
    g_main_screen_layers |= DISPLAY_LAYER_BG0;
}

void dScMgCurling2_c::reset_scroll()
{
    scroll_idx = CURLING2_NONE;
}

void dScMgCurling2_c::reset_game()
{
    int i;
    for (i = 0; i < STONE_NUM; i++) {
        m_stone[i].x = 0;
        m_stone[i].y = 0;
        m_stone[i].speed = 0;
        m_stone[i].prev_x = 0;
        m_stone[i].prev_y = 0;
        m_stone[i].snd = 0;
        m_stone[i].spin_vel = 0;
        m_stone[i].spin_angle = 0;
        m_stone[i].angle = 0;
        m_stone[i].state = CURLING2_STONE_WAIT;
        m_stone[i].active = 0;
        m_stone[i].visible = 0;
    }

    for (i = 0; i < CURLING2_NUM_THROWS; i++) {
        m_mark[i].x = 0;
        m_mark[i].y = 0;
        m_mark[i].value = 0;
        m_mark[i].countdown = 0;
        m_mark[i].enable = 0;
        m_mark[i].drawn = 0;
    }

    m_spawn_timer = 0;
    thrown = 0;
    m_drag_x = 0;
    m_drag_y = 0;
    m_grab_offset_x = 0;
    m_grab_offset_y = 0;
    m_throw_speed = 0;
    m_throw_angle = 0;
    m_drag_state = CURLING2_DRAG_BEGIN;
    m_cursor_visible = 0;
    spawning = 0;
    game_over = 0;
    m_state_timer = 0;
    m_unused_throw_word = 0;
    snd_cooldown = 0;
    mg_submit_score(0);
    clear_values();
}

void dScMgCurling2_c::start_round(int)
{
    m_state = CURLING2_BEGIN_ROUND;
    reset_game();
    scroll();
    G2_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_MAIN, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_SUB, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    m_top_record = mg_get_top_record();
}

s32 dScMgCurling2_c::render()
{
    mg_draw_top_left_counter(mg_get_top_record());
    draw_marks();
    draw_counter();
    draw_stones();
    draw_values();
    draw_pieces();
    draw_cursor();
    return 1;
}

s32 dScMgCurling2_c::behavior()
{
    (this->*s_curling2_behavior_table[m_state])();
    step_pieces();
    age_values();
    return 1;
}

s32 dScMgCurling2_c::init_resources()
{
    char* bg_chars = (char*)ov004_load_file_by_path(&s_curling2_bg_jokyu_ncg_path);
    void* f;
    void* c7;
    void* c8;
    volatile u16 bg2_fill;
    volatile u16 bg0_fill;

    if (bg_chars == 0)
        return 0;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(CURLING2_BG_PRIORITY);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x20000
    );
    decompress_lz16(bg_chars, G2_GetBG3CharPtr());

    f = load_file(ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN);
    GX_LoadBGPltt(f, CURLING2_BG_PLTT_OFFSET, CURLING2_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_JOKYU_CURLING1_NSC_BIN);
    GX_LoadBG3Scr(f, 0, CURLING2_SCREEN_BYTES);
    deallocate(f);

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(CURLING2_BG_PRIORITY);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x20000
    );

    f = load_file(ASSET_D_2D_MG_BG_JOKYU_CURLING1_MATO_NSC_BIN);
    {
        char* b = (char*)G2_GetBG2ScrPtr();
        bg2_fill = CURLING2_BG_FILL;
        MI_CpuFill16(b, bg2_fill, CURLING2_FILL_BYTES);
    }
    GX_LoadBG2Scr(f, 0, CURLING2_SCREEN_BYTES);

    G2_SetBG0Priority(CURLING2_BG_PRIORITY);
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xb000,
            GX_BG_CHARBASE_0x20000,
            GX_BG_EXTPLTT_01
    );
    {
        char* b = (char*)G2_GetBG0ScrPtr();
        bg0_fill = CURLING2_BG_FILL;
        MI_CpuFill16(b, bg0_fill, CURLING2_FILL_BYTES);
    }
    GX_LoadBG0Scr(f, 0, CURLING2_SCREEN_BYTES);
    deallocate(f);

    c7 = load_file(ASSET_D_2D_MG_CURLING_NCG_BIN);
    c8 = load_file(ASSET_D_2D_MG_CURLING_NCL_BIN);
    decompress_lz16(c7, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(c8, 0, CURLING2_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    G2S_SetBG2Priority(CURLING2_BG_PRIORITY);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000, GX_BG_CHARBASE_0x14000
    );
    decompress_lz16(bg_chars, G2S_GetBG2CharPtr());

    f = load_file(ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN);
    GXS_LoadBGPltt(f, CURLING2_BG_PLTT_OFFSET, CURLING2_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_JOKYU_CURLING2_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, CURLING2_SCREEN_BYTES);
    deallocate(f);

    ov004_deallocate(bg_chars);

    decompress_lz16(c7, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(c8, 0, CURLING2_OBJ_PLTT_BYTES);
    deallocate(c7);
    deallocate(c8);

    reset_game();
    reset_scroll();
    scroll();
    spawning = 1;
    m_spawn_timer = 0;
    m_counter_visible = 1;
    next_stone();
    seed_pieces();
    m_state = CURLING2_PLAY;
    mg_set_top_screen_y_offset(CURLING2_TOP_SCREEN_Y_OFFSET);
    m_state_timer = CURLING2_STATE_DELAY;
    m_run_during_fade = 1;
    G2_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_MAIN, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_SUB, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    m_top_record = mg_get_top_record();
    return 1;
}

void* d_sc_mg_curling2_c_class_init()
{
    return new dScMgCurling2_c;
}

BaseSpawnInfo<void> g_profile_mg_curling_j = { d_sc_mg_curling2_c_class_init, 375, 375 };

PMF0 s_curling2_behavior_table[5] = {
    &dScMgCurling2_c::begin_round, &dScMgCurling2_c::run_throw, &dScMgCurling2_c::next_throw,
    &dScMgCurling2_c::end_round,   &dScMgCurling2_c::idle,
};
PMF1 s_curling2_stone_table[4] = {
    &dScMgCurling2_c::stone_wait,
    &dScMgCurling2_c::slide_stone,
    &dScMgCurling2_c::stone_rest,
    &dScMgCurling2_c::stone_steer,
};
PMF0 s_curling2_drag_table[2] = {
    &dScMgCurling2_c::drag_begin,
    &dScMgCurling2_c::drag_update,
};
PMF s_curling2_step_mode_table[3] = {
    &dScMgCurling2_c::pick_step_mode,
    &dScMgCurling2_c::step_x_only,
    &dScMgCurling2_c::step_x_and_y,
};
PMF s_curling2_step_x_fast_table[4] = {
    &dScMgCurling2_c::step_x_pick_fast,
    &dScMgCurling2_c::step_x_push_pos_fast,
    &dScMgCurling2_c::step_x_push_neg_fast,
    &dScMgCurling2_c::step_x_settle_fast,
};
PMF s_curling2_step_x_table[4] = {
    &dScMgCurling2_c::step_x_pick,
    &dScMgCurling2_c::step_x_push_pos,
    &dScMgCurling2_c::step_x_push_neg,
    &dScMgCurling2_c::step_x_settle,
};
PMF s_curling2_step_y_table[3] = {
    &dScMgCurling2_c::step_y_restart,
    &dScMgCurling2_c::step_y_ramp_up,
    &dScMgCurling2_c::step_y_ramp_down,
};
