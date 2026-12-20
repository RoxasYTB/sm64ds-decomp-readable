enum DScMgCoinCAssetId {
    ASSET_D_2D_MG_BG_WRECKING_CREW_DOWN_NSC_BIN = 0x00a8,
    ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN = 0x00a9,
    ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN = 0x00aa,
    ASSET_D_2D_MG_BG_WRECKING_CREW_UP_NSC_BIN = 0x00ab,
    ASSET_D_2D_MG_WRECKING_CREW_NCG_BIN = 0x010a,
    ASSET_D_2D_MG_WRECKING_CREW_NCL_BIN = 0x010b
};

#include "minigame/minigame_number.h"
#include "base_types.h"
#include "engine/render/sprite_attributes.h"
#include "engine/math/matrix_2d.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "minigame/coincentration.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"

#define COIN_COLS             8
#define COIN_NUM_ROWS_EMPTY   3
#define COIN_NUM_HOP_SIDES    2
#define COIN_CENTER_X         0x80
#define COIN_PAN_RANGE        0x3c
#define COIN_ALL_TRACKS       0xffff
#define COIN_SPARKLE_SPEED    0x2000
#define COIN_SPARKLE_FRAMES   0x18
#define COIN_COUNT_IN_FRAMES  128
#define COIN_HIT_DELAY        64
#define COIN_END_DELAY        192
#define COIN_RESULT_DELAY     112
#define COIN_PERFECT_BANNER_AT 32
#define COIN_BANNER_X         0x80
#define COIN_BLINK_X          0xe0
#define COIN_BLINK_Y          0xa0
#define COIN_BG3_CHAR_OFFSET  0x4000
#define COIN_BG_PLTT_OFFSET   0x1e0
#define COIN_BG_PLTT_BYTES    0x20
#define COIN_SCREEN_BYTES     0x800
#define COIN_OBJ_PLTT_BYTES   0x100
#define COIN_TOP_SCREEN_Y_OFFSET 0x20
#define COIN_BAG_PARK_FRAMES  0x30
#define COIN_CAPTION_LOOP_FRAMES 8
#define COIN_CAPTION_RELEASE_FRAME 2
#define COIN_CAPTION_COUNT_IN_FRAMES 4
#define COIN_CAPTION_START_SPRITE 3
#define COIN_POPUP_FRAMES     24
#define COIN_BURST_SPARKLES   4
#define COIN_NUM_SPARKLES     32
#define COIN_POPUP_TILE_X     0x10
#define COIN_SCORE_LABEL_PLAYER 8
#define COIN_SCORE_LABEL_RIVAL  4
#define COIN_SCORE_LABEL_CREDITS 1
#define COIN_SCORE_LABEL_X    128
#define COIN_SCORE_PLAYER_LABEL_Y 24
#define COIN_SCORE_PLAYER_ROW_Y 0x28
#define COIN_SCORE_PLAYER_ICON_X 0x68
#define COIN_SCORE_PLAYER_CREDITS_X 122
#define COIN_SCORE_PLAYER_CREDITS_Y 40
#define COIN_SCORE_PLAYER_NUM_X 0x8c
#define COIN_SCORE_RIVAL_LABEL_Y 80
#define COIN_SCORE_RIVAL_ROW_Y 0x60
#define COIN_SCORE_RIVAL_ICON_X 0x6c
#define COIN_SCORE_RIVAL_CREDITS_X 126
#define COIN_SCORE_RIVAL_CREDITS_Y 96
#define COIN_SCORE_RIVAL_NUM_X 0x90
#define COIN_SCORE_TICK_FRAMES 8
#define COIN_HIT_HALF         0x10
#define COIN_CELL_HALF_W      0x10
#define COIN_BLOCK_FALL_MARGIN 0x20
#define COIN_FX_FRAMES        0x20
#define COIN_BLOCK_ROW_BASE   3
#define COIN_HIT_LIMIT        2
#define COIN_HIT_LIMIT_ALT    5
#define COIN_BLOCK_REACH_PX   6
#define COIN_NUM_BLOCK_HOPS   3
#define COIN_WALL_MARGIN      8
#define COIN_SCREEN_W         0x100
#define COIN_BLOCK_NUM_FRAMES 4
#define COIN_NUM_BLOCKS       0x28
#define COIN_NUM_BLOCKS_ALT   0x10
#define COIN_BG3_PRIORITY     3

#define BAG_IDLE        0
#define BAG_RISE        1
#define BAG_PARKED      2
#define BAG_BOUNCE_DOWN 3

#define CAPTION_DELAY    0
#define CAPTION_COUNT_IN 1
#define CAPTION_BLINK    2
#define CAPTION_HIDDEN   3
#define CAPTION_LOOP     4

#define COIN_STATE_WAIT_TOUCH 0
#define COIN_STATE_HOP        1
#define COIN_STATE_SETTLED    2

#define BLOCK_WAITING      0
#define BLOCK_HOP_DOWN     1
#define BLOCK_WANDER       2
#define BLOCK_DROP_ON_COIN 3
#define BLOCK_RESTING      4
#define BLOCK_FALL_IN      5

#define PHASE_IDLE        0
#define PHASE_INTRO       1
#define PHASE_PLAY        2
#define PHASE_SETTLE      3
#define PHASE_SCORE_DELAY 4
#define PHASE_RESULT      5

#pragma defer_codegen off

enum {
    COIN_COUNT = 24,
    SPARKLE_COUNT = 32,
    POPUP_COUNT = 24,
    RESULT_PHASE = 5,
    BOUNCER_DONE = 6,
    COIN_SETTLED = 2,
    kGravity = 0x400,
    FALL_STEP = 0x100,
    HOP_VY = -0x3000,
    KICK_VY = -0x4000,
    PARKED_Y = -0xf0000,
    PARK_ROW = -0xf0,
    OFF_BOTTOM = 0xd0,
    kSpinStep = 0x400,
    SPARKLE_FALL = 0x180,
    SPARKLE_DRAG = 0x180,
    SPARKLE_CAP = 0x300,
    CAPTION_HOLD = 0x3c,
    COUNT_IN_DELAY = 180,
    START_DELAY = 40,
    CHIME_AT = 0x18,
    BAG_REST_X = 0x8e000,
    BAG_REST_Y = -0x43000,
    CAPTION_X = 0x70000,
    CAPTION_Y = 0x98000,
    kSndBounce = 0xef,
    SND_READY = 0xf0,
    SND_CHIME = 0xf1,
    TILE_ROWS = 3,
    TILE_COLS = 0x10,
    TILE_STEP = 0x20
};

extern "C" {
extern const int s_coin_bag_row_top_y[];
extern const int s_coin_bag_row_height[];
extern const int s_coin_bag_hop_vx[];
OamEntry s_coin_caption_sprite0 = { 0x00f0, 0x81f0, 0x40a5, 0xffff };
OamEntry s_coin_caption_sprite1[3] = {
    { 0x00f0, 0x81f0, 0x40ae, 0x0000 },
    { 0x40e8, 0x01f8, 0x408f, 0x0000 },
    { 0x8000, 0x0010, 0x40f2, 0xffff },
};
OamEntry s_coin_caption_sprite2[3] = {
    { 0x00f0, 0x81f0, 0x40a9, 0x0000 },
    { 0x40e8, 0x01f8, 0x408a, 0x0000 },
    { 0x8000, 0x0010, 0x40ed, 0xffff },
};
OamEntry s_coin_caption_sprite3 = { 0x00f0, 0x81f0, 0x40b3, 0xffff };
OamEntry s_coin_caption_sprite4[10] = {
    { 0x00f0, 0x01f9, 0x40b4, 0x0000 }, { 0x00f8, 0x01f9, 0x40d4, 0x0000 },
    { 0x0000, 0x01f9, 0x40f4, 0x0000 }, { 0x0008, 0x01f9, 0x4118, 0x0000 },
    { 0x00ee, 0x4001, 0x40b5, 0x0000 }, { 0x40fe, 0x0001, 0x40f5, 0x0000 },
    { 0x4006, 0x0001, 0x4119, 0x0000 }, { 0x0006, 0x0011, 0x411b, 0x0000 },
    { 0x8000, 0x01f1, 0x40f7, 0x0000 }, { 0x00f0, 0x01f1, 0x40b7, 0xffff },
};
OamEntry s_coin_caption_sprite5[9] = {
    { 0x80e8, 0x800c, 0x40bc, 0x0000 }, { 0x80e8, 0x81f9, 0x4098, 0x0000 },
    { 0x80e8, 0x4009, 0x409a, 0x0000 }, { 0x4008, 0x01f9, 0x4118, 0x0000 },
    { 0x0008, 0x0009, 0x411a, 0x0000 }, { 0x80f0, 0x4011, 0x40bb, 0x0000 },
    { 0x80f8, 0x01f1, 0x40d7, 0x0000 }, { 0x0008, 0x01f1, 0x4117, 0x0000 },
    { 0x00f0, 0x01f1, 0x40b7, 0xffff },
};
OamEntry s_coin_caption_sprite6[8] = {
    { 0x80e8, 0x81f9, 0x4098, 0x0000 }, { 0x80e8, 0x4009, 0x409a, 0x0000 },
    { 0x4008, 0x01f9, 0x4118, 0x0000 }, { 0x0008, 0x0009, 0x411a, 0x0000 },
    { 0x80f0, 0x4011, 0x40bb, 0x0000 }, { 0x80f8, 0x01f1, 0x40d7, 0x0000 },
    { 0x0008, 0x01f1, 0x4117, 0x0000 }, { 0x00f0, 0x01f1, 0x40b7, 0xffff },
};
OamEntry s_coin_caption_sprite7[7] = {
    { 0x80e5, 0x81f9, 0x4121, 0x0000 }, { 0x80e5, 0x4009, 0x4123, 0x0000 },
    { 0x4005, 0x01f9, 0x41a1, 0x0000 }, { 0x0005, 0x0009, 0x41a3, 0x0000 },
    { 0x80e5, 0x41f1, 0x4120, 0x0000 }, { 0x80ed, 0x0011, 0x4144, 0x0000 },
    { 0x00fd, 0x0011, 0x4184, 0xffff },
};
OamEntry s_coin_caption_sprite8[4] = {
    { 0x40f8, 0x81fa, 0x4166, 0x0000 },
    { 0x4008, 0x41fa, 0x41a6, 0x0000 },
    { 0x0008, 0x001a, 0x41aa, 0x0000 },
    { 0x8000, 0x01f2, 0x4185, 0xffff },
};
OamEntry s_coin_caption_sprite9[7] = {
    { 0x00f8, 0x400a, 0x4168, 0x0000 }, { 0x4008, 0x000a, 0x41a8, 0x0000 },
    { 0x0008, 0x001a, 0x41aa, 0x0000 }, { 0x00f8, 0x41fa, 0x4126, 0x0000 },
    { 0x4008, 0x01f2, 0x41a5, 0x0000 }, { 0x0008, 0x0002, 0x41a7, 0x0000 },
    { 0x0000, 0x01f2, 0x4185, 0xffff },
};
OamEntry* s_coin_caption_sprites[] = {
    &s_coin_caption_sprite0, s_coin_caption_sprite1, s_coin_caption_sprite2, &s_coin_caption_sprite3,
    s_coin_caption_sprite4,  s_coin_caption_sprite5, s_coin_caption_sprite6, s_coin_caption_sprite7,
    s_coin_caption_sprite8,  s_coin_caption_sprite9,
};
extern const unsigned char s_coin_caption_loop_times[];
extern const unsigned char s_coin_caption_loop_sprites[];
extern const unsigned char s_coin_caption_blink_times[];
extern const unsigned char s_coin_caption_blink_sprites[];
extern const u16 s_coin_caption_count_in_times[];
extern const u8 s_coin_caption_count_in_sprites[];
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern const int s_coin_sparkle_spawn_offsets[];
extern const u16 s_coin_sparkle_angles[];
OamEntry s_coin_popup_sprite0 = { 0x40f8, 0x81f0, 0x100a, 0xffff };
OamEntry* s_coin_popup_sprites = &s_coin_popup_sprite0;
extern const int s_coin_popup_y[];
extern "C" OamEntry* s_mg_text_sprites_english[];
extern "C" OamEntry* s_mg_text_sprites_spanish[];
extern "C" OamEntry* s_mg_text_sprites_french[];
extern "C" OamEntry* s_mg_text_sprites_german[];
extern "C" OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_coin_score_player_sprites[] = {
    s_mg_text_sprites_english, s_mg_text_sprites_spanish, s_mg_text_sprites_french,
    s_mg_text_sprites_german,  s_mg_text_sprites_italian,
};
extern int get_game_language(void);
extern void mg_draw_credits_icon(int x, int y, int screen, int priority);
struct OamEntry;
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
OamEntry s_coin_values_sprite1 = { 0x00f0, 0x81f0, 0x10a0, 0xffff };
OamEntry s_coin_values_sprite0 = { 0x00f0, 0x81f0, 0x1004, 0xffff };
OamEntry* s_coin_values_sprites[] = { &s_coin_values_sprite0, &s_coin_values_sprite1 };
OamEntry s_coin_sparkle_sprite1 = { 0x00fc, 0x01fc, 0x1031, 0xffff };
OamEntry s_coin_sparkle_sprite0 = { 0x00fc, 0x01fc, 0x1030, 0xffff };
OamEntry* s_coin_sparkle_sprites[] = { &s_coin_sparkle_sprite0, &s_coin_sparkle_sprite1 };
OamEntry s_coin_bag_sprite1 = { 0x00f0, 0x81f0, 0x512b, 0xffff };
OamEntry s_coin_bag_sprite0 = { 0x00f0, 0x81f0, 0x512f, 0xffff };
OamEntry* s_coin_bag_sprites[] = { &s_coin_bag_sprite0, &s_coin_bag_sprite1 };
extern void mg_render_sprite_both_pal_mtx(OamEntry* obj, int x, int y, int w, Mat2x2* mtx);
extern const int s_coin_row_y[];
extern void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
extern const u16 s_coin_block_frame_sprites[];

extern OamEntry s_coin_blocks_sprite2[];
extern OamEntry s_coin_blocks_sprite1[];
extern OamEntry s_coin_blocks_sprite0[];
OamEntry* s_coin_blocks_sprites[] = { s_coin_blocks_sprite0, s_coin_blocks_sprite1, s_coin_blocks_sprite2 };
extern const int s_coin_block_fall_row_y[];
extern const int s_coin_block_drop_row_y[];
extern const int s_coin_block_wander_row_y[];
extern const int s_coin_block_wander_row_height[];
extern const int s_coin_block_hop_row_y[];
extern const int s_coin_block_hop_row_height[];
extern const int s_coin_block_hop_vx[];
extern const u16 s_coin_block_frame_times[];
extern void free_gfx_slots_by_id(int arg);
extern void mg_play_jingle(void* id);
extern int mg_get_top_record(void);
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern int g_frame_step;
extern void random_state_seed(int* p, int v);
}
extern void play_sound_with_track_pan(int seq_arc_no, int index, int track_mask, int pan);

typedef void (dScMgCoin_c::*coin_pmf)(int);
struct CoinPmfEntry {
    coin_pmf pmf;
};
typedef void (dScMgCoin_c::*pmf_behavior)();
struct EntryBehavior {
    pmf_behavior pmf;
};
extern "C" {
EntryBehavior s_coin_phase_state_table[6]
        = { { &dScMgCoin_c::phase_state_idle },        { &dScMgCoin_c::phase_state_intro },
            { &dScMgCoin_c::phase_state_play },        { &dScMgCoin_c::phase_state_settle },
            { &dScMgCoin_c::phase_state_score_delay }, { &dScMgCoin_c::phase_state_result } };
CoinPmfEntry s_coin_block_state_table[6]
        = { { &dScMgCoin_c::block_state_waiting }, { &dScMgCoin_c::block_state_hop_down },
            { &dScMgCoin_c::block_state_wander },  { &dScMgCoin_c::block_state_drop_on_coin },
            { &dScMgCoin_c::block_state_resting }, { &dScMgCoin_c::block_state_fall_in } };
CoinPmfEntry s_coin_coin_state_table[3] = { { &dScMgCoin_c::coin_state_wait_touch },
                                            { &dScMgCoin_c::coin_state_hop },
                                            { &dScMgCoin_c::coin_state_settled } };
CoinPmfEntry s_coin_caption_state_table[5] = { { &dScMgCoin_c::caption_state_delay },
                                               { &dScMgCoin_c::caption_state_count_in },
                                               { &dScMgCoin_c::caption_state_blink },
                                               { &dScMgCoin_c::caption_state_hidden },
                                               { &dScMgCoin_c::caption_state_loop } };
CoinPmfEntry s_coin_bag_state_table[4] = { { &dScMgCoin_c::bag_state_idle },
                                           { &dScMgCoin_c::bag_state_rise },
                                           { &dScMgCoin_c::bag_state_parked },
                                           { &dScMgCoin_c::bag_state_bounce_down } };
}

dScMgCoin_c::~dScMgCoin_c()
{ }

#pragma push
#pragma opt_propagation off
void dScMgCoin_c::bag_draw()
{
    if (m_bouncer[0].shown == 0)
        return;
    {
        u16 idx_h_value = m_bouncer[0].spin;
        s32 xr = m_bouncer[0].x;
        s32 yr = m_bouncer[0].y;

        int i = (idx_h_value >> 4) * 2;
        Mat2x2 mtx;
        u8 idx_l = m_bouncer[0].sprite;

        mtx.m00 = FX_MUL(FX_SinCosTable_[i + 1], FX32_CONST(1.0));
        mtx.m01 = FX_MUL(FX_SinCosTable_[i], FX32_CONST(1));
        mtx.m10 = -FX_MUL(FX_SinCosTable_[i], FX32_CONST(1));
        mtx.m11 = FX_MUL(FX_SinCosTable_[i + 1], FX32_CONST(1));
        mg_render_sprite_both_pal_mtx(s_coin_bag_sprites[idx_l], xr >> 12, yr >> 12, -1, &mtx);
    }
}
#pragma pop

void dScMgCoin_c::bag_state_bounce_down(int i)
{
    int height;
    int stage_index;

    m_bouncer[i].x += m_bouncer[i].vx;
    m_bouncer[i].y += m_bouncer[i].vy;
    m_bouncer[i].vy += kGravity;
    if (m_bouncer[i].vx > 0)
        m_bouncer[i].spin += kSpinStep;
    else
        m_bouncer[i].spin -= kSpinStep;

    height = m_bouncer[i].y >> 12;
    stage_index = m_bouncer[i].stage;

    if (stage_index >= BOUNCER_DONE) {
        if (height >= OFF_BOTTOM) {
            m_bouncer[i].shown = 0;
            m_bouncer[i].active = 0;
        }
        return;
    }

    if (m_bouncer[i].bounces_left != 0) {
        if (height < (s_coin_bag_row_top_y[stage_index] - s_coin_bag_row_height[stage_index]))
            return;
        m_bouncer[i].vx = s_coin_bag_hop_vx[MG_RAND(COIN_NUM_HOP_SIDES)];
        m_bouncer[i].vy = HOP_VY;
        m_bouncer[i].bounces_left--;
        play_bank2_at_screen_x(kSndBounce, m_bouncer[i].x);
        if (m_bouncer[i].bounces_left == 0)
            m_bouncer[i].stage++;
    } else {
        m_bouncer[i].bounces_left = 1;
    }
}

void dScMgCoin_c::bag_state_parked(int index)
{
    if (m_bouncer[index].countdown != 0) {
        m_bouncer[index].countdown--;
        return;
    }
    m_bouncer[index].state = BAG_BOUNCE_DOWN;
    m_bouncer[index].vy = 0;
    m_bouncer[index].bounces_left = 1;
    m_bouncer[index].stage = 0;
    this->spawn_blocks();
}

void dScMgCoin_c::bag_state_rise(int index)
{
    m_bouncer[index].y += m_bouncer[index].vy;
    m_bouncer[index].vy -= FALL_STEP;
    m_bouncer[index].spin += kSpinStep;
    if ((m_bouncer[index].y >> 12) > PARK_ROW)
        return;
    m_bouncer[index].y = PARKED_Y;
    m_bouncer[index].state = BAG_PARKED;
    m_bouncer[index].countdown = COIN_BAG_PARK_FRAMES;
    this->spawn_blocks();
}

void dScMgCoin_c::bag_release()
{
    m_bouncer[0].state = BAG_RISE;
    m_bouncer[0].sprite = 1;
    m_bouncer[0].vx = 0;
    m_bouncer[0].vy = KICK_VY;
}

void dScMgCoin_c::bag_state_idle(int)
{ }

void dScMgCoin_c::bag_update()
{
    if (this->m_bouncer[0].active == 0)
        return;

    int state = this->m_bouncer[0].state;
    (this->*s_coin_bag_state_table[state].pmf)(0);
}

void dScMgCoin_c::bag_show()
{
    m_bouncer[0].active = 1;
    m_bouncer[0].shown = 1;
    m_bouncer[0].sprite = 0;
    m_bouncer[0].state = BAG_IDLE;
    m_bouncer[0].spin = 0;
    m_bouncer[0].x = BAG_REST_X;
    m_bouncer[0].y = BAG_REST_Y;
}

void dScMgCoin_c::bag_hide()
{
    m_bouncer[0].active = 0;
    m_bouncer[0].shown = 0;
}

void dScMgCoin_c::caption_finish()
{
    m_caption[0].state = CAPTION_LOOP;
    m_caption[0].frame = 0;
    m_caption[0].frame_time = 0;
    m_caption_latch = 1;
}

void dScMgCoin_c::caption_trigger()
{
    if (m_caption_latch != 0)
        return;

    if (m_caption[0].state == CAPTION_BLINK) {
        m_caption[0].delay = CAPTION_HOLD;
        return;
    }

    m_caption[0].delay = CAPTION_HOLD;
    m_caption[0].state = CAPTION_BLINK;
    m_caption[0].frame = 0;
    m_caption[0].frame_time = 0;
}

void dScMgCoin_c::caption_draw()
{
    if (m_caption[0].visible == 0)
        return;

    render_oam_main_screen(
            s_coin_caption_sprites[m_caption[0].sprite], m_caption[0].x >> 12, m_caption[0].y >> 12, -1, -1
    );
}

void dScMgCoin_c::caption_state_loop(int index)
{
    m_caption[index].frame_time++;
    if (m_caption[index].frame_time < s_coin_caption_loop_times[m_caption[index].frame])
        return;

    m_caption[index].frame_time = 0;
    m_caption[index].frame++;
    if (m_caption[index].frame >= COIN_CAPTION_LOOP_FRAMES)
        m_caption[index].frame = 1;
    else
        m_caption[index].sprite = s_coin_caption_loop_sprites[m_caption[index].frame];
}

void dScMgCoin_c::caption_state_hidden(int index)
{
    m_caption[index].sprite = 0;
}

void dScMgCoin_c::caption_state_blink(int index)
{
    m_caption[index].frame_time++;
    if (m_caption[index].frame_time >= s_coin_caption_blink_times[m_caption[index].frame]) {
        m_caption[index].frame_time = 0;
        m_caption[index].frame++;
        m_caption[index].frame &= 1;
    }
    m_caption[index].sprite = s_coin_caption_blink_sprites[m_caption[index].frame];
    if (m_phase == RESULT_PHASE)
        return;
    if (m_caption[index].delay != 0) {
        m_caption[index].delay--;
        return;
    }
    m_caption[index].state = CAPTION_HIDDEN;
    m_caption[index].frame = 0;
    m_caption[index].frame_time = 0;
    m_caption[index].delay = 0;
}

void dScMgCoin_c::caption_state_count_in(int index)
{
    m_caption[index].frame_time++;
    if (m_caption[index].frame_time < s_coin_caption_count_in_times[m_caption[index].frame])
        return;
    m_caption[index].frame_time = 0;
    m_caption[index].frame++;
    if (m_caption[index].frame == COIN_CAPTION_RELEASE_FRAME) {
        bag_release();
        Audio::play_bank2_2_d(SND_READY);
    }
    if (m_caption[index].frame >= COIN_CAPTION_COUNT_IN_FRAMES) {
        m_caption[index].delay = COUNT_IN_DELAY;
        m_caption[index].state = CAPTION_BLINK;
        m_caption[index].frame = 0;
        m_caption[index].frame_time = 0;
        m_phase++;
    } else {
        m_caption[index].sprite = s_coin_caption_count_in_sprites[m_caption[index].frame];
    }
}

void dScMgCoin_c::caption_state_delay(int index)
{
    if (m_caption[index].delay != 0) {
        m_caption[index].delay--;
        if (m_caption[index].delay == CHIME_AT)
            Audio::play_bank2_2_d(SND_CHIME);
        return;
    }
    m_caption[index].state = CAPTION_COUNT_IN;
    m_caption[index].frame_time = 0;
}

void dScMgCoin_c::caption_update()
{
    if (this->m_caption[0].active == 0)
        return;

    int state = this->m_caption[0].state;
    (this->*s_coin_caption_state_table[state].pmf)(0);
}

void dScMgCoin_c::caption_show()
{
    m_caption[0].active = 1;
    m_caption[0].state = CAPTION_DELAY;
    m_caption[0].visible = 1;
    m_caption[0].delay = START_DELAY;
    m_caption[0].frame_time = 0;
    m_caption[0].sprite = COIN_CAPTION_START_SPRITE;
    m_caption[0].frame = 0;
    m_caption[0].x = CAPTION_X;
    m_caption[0].y = CAPTION_Y;
}

void dScMgCoin_c::caption_reset()
{
    m_caption[0].active = 0;
    m_caption[0].visible = 1;
}

void dScMgCoin_c::draw_result_prompt()
{
    if (m_phase != RESULT_PHASE)
        return;
    if (m_countdown > COIN_COUNT_IN_FRAMES)
        return;
    if (m_countdown == 0)
        return;

    draw_blink_sprite(COIN_BLINK_X, COIN_BLINK_Y);
}

void dScMgCoin_c::draw_result_numbers()
{
    int i;
    if (m_phase == RESULT_PHASE) {
        if (m_countdown == 0)
            return;
    }
    for (i = 0; i < POPUP_COUNT; i++) {
        if (m_popups[i].flag != 0) {
            mg_draw_big_number(m_popups[i].x >> 12, m_popups[i].y >> 12, m_popups[i].value, 0, -1, 0, 0);
        }
    }
}

void dScMgCoin_c::popup_update_all()
{
    int i;
    for (i = 0; i < POPUP_COUNT; i++) {
        if (m_popups[i].live != 0 && m_popups[i].timer != 0) {
            m_popups[i].timer--;
            if ((s16)m_popups[i].timer <= 0)
                m_popups[i].flag = 1;
        }
    }
}

void dScMgCoin_c::popup_spawn(int index)
{
    m_popups[index].x = m_coins[index].x;
    m_popups[index].y = m_coins[index].y;
    m_popups[index].value = m_coins[index].value;
    m_popups[index].live = 1;
    m_popups[index].timer = COIN_POPUP_FRAMES;
}

void dScMgCoin_c::sparkle_draw_all()
{
    int i;
    for (i = 0; i < SPARKLE_COUNT; i++) {
        if (m_sparkles[i].visible != 0) {
            int sprite = m_sparkles[i].sprite;
            int x = m_sparkles[i].x;
            int y = m_sparkles[i].y;
            mg_render_sprite_both_mtx(s_coin_sparkle_sprites[sprite], x >> 12, y >> 12, 0);
        }
    }
}

void dScMgCoin_c::sparkle_update_all()
{
    int i;
    for (i = 0; i < SPARKLE_COUNT; i++) {
        if (m_sparkles[i].active != 0) {
            if (m_sparkles[i].life != 0) {
                m_sparkles[i].life -= 1;
            } else {
                m_sparkles[i].active = 0;
                m_sparkles[i].visible = 0;
                return;
            }
            m_sparkles[i].x += m_sparkles[i].vx;
            m_sparkles[i].y += m_sparkles[i].vy;
            m_sparkles[i].vy += SPARKLE_FALL;
            if (m_sparkles[i].vx > SPARKLE_CAP)
                m_sparkles[i].vx -= SPARKLE_DRAG;
            else if (m_sparkles[i].vx < -SPARKLE_CAP)
                m_sparkles[i].vx += SPARKLE_DRAG;
        }
    }
}

void dScMgCoin_c::sparkle_burst(int coin_index)
{
    int i;
    for (i = 0; i < COIN_BURST_SPARKLES; i++) {
        if (m_sparkles[i].active == 0) {
            m_sparkles[i].active = 1;
            m_sparkles[i].visible = 1;
            m_sparkles[i].x = m_coins[coin_index].x + (s_coin_sparkle_spawn_offsets[i * 2] << 12);
            m_sparkles[i].y = m_coins[coin_index].y + (s_coin_sparkle_spawn_offsets[i * 2 + 1] << 12);
            {
                m_sparkles[i].vx = FX_MUL(FX_CosIdx(s_coin_sparkle_angles[i] >> 4), COIN_SPARKLE_SPEED);
                m_sparkles[i].vy = FX_MUL(FX_SinIdx(s_coin_sparkle_angles[i] >> 4), COIN_SPARKLE_SPEED);
            }
            m_sparkles[i].life = COIN_SPARKLE_FRAMES;
        }
    }
}

void dScMgCoin_c::popup_draw_all()
{
    int i;
    int x, y, j;
    for (i = 0; i < TILE_ROWS; i++) {
        y = s_coin_popup_y[i];
        x = COIN_POPUP_TILE_X;
        for (j = 0; j < TILE_COLS; j++) {
            mg_render_sprite_both_mtx(s_coin_popup_sprites, x, y, 0);
            x += TILE_STEP;
        }
    }
}

void dScMgCoin_c::draw_score_player()
{
    int lang;
    if (m_phase < PHASE_PLAY)
        return;

    lang = get_game_language();
    render_oam_main_screen(
            s_coin_score_player_sprites[lang][COIN_SCORE_LABEL_PLAYER],
            COIN_SCORE_LABEL_X,
            COIN_SCORE_PLAYER_LABEL_Y,
            -1,
            -1
    );
    mg_draw_credits_icon(COIN_SCORE_PLAYER_ICON_X, COIN_SCORE_PLAYER_ROW_Y, 1, -1);
    lang = get_game_language();
    draw_oam_sprite(
            s_coin_score_player_sprites[lang][COIN_SCORE_LABEL_CREDITS],
            COIN_SCORE_PLAYER_CREDITS_X,
            COIN_SCORE_PLAYER_CREDITS_Y,
            0
    );
    mg_draw_big_number(
            COIN_SCORE_PLAYER_NUM_X, COIN_SCORE_PLAYER_ROW_Y, m_player_score, 1, -1, MG_BIGNUM_START, 0
    );
}

void dScMgCoin_c::draw_score_rival()
{
    int lang;
    int count;
    if (m_phase < PHASE_PLAY)
        return;

    lang = get_game_language();
    render_oam_main_screen(
            s_coin_score_player_sprites[lang][COIN_SCORE_LABEL_RIVAL],
            COIN_SCORE_LABEL_X,
            COIN_SCORE_RIVAL_LABEL_Y,
            -1,
            -1
    );
    mg_draw_credits_icon(COIN_SCORE_RIVAL_ICON_X, COIN_SCORE_RIVAL_ROW_Y, 1, -1);
    lang = get_game_language();
    draw_oam_sprite(
            s_coin_score_player_sprites[lang][COIN_SCORE_LABEL_CREDITS],
            COIN_SCORE_RIVAL_CREDITS_X,
            COIN_SCORE_RIVAL_CREDITS_Y,
            0
    );
    if (g_mg_scene != 0)
        count = g_mg_scene->m_credits_shown;
    else
        count = 0;
    mg_draw_big_number(COIN_SCORE_RIVAL_NUM_X, COIN_SCORE_RIVAL_ROW_Y, count, 1, -1, MG_BIGNUM_START, 0);
}

void dScMgCoin_c::score_update()
{
    if (m_score.running == 0)
        return;
    if (m_score.total == m_score.shown)
        return;
    m_score.tick++;
    if (m_score.tick < COIN_SCORE_TICK_FRAMES)
        return;
    m_score.tick = 0;
    m_score.shown++;
}

void dScMgCoin_c::draw_coin_values()
{
    int i;
    int v1, v2;
    if (m_phase == RESULT_PHASE && m_countdown == 0)
        return;

    v1 = 0;
    v2 = 0;
    for (i = 0; i < COIN_COUNT; i++) {
        int st = m_coins[i].state;
        int sprite = (st == COIN_SETTLED) ? 1 : v1;
        int x = m_coins[i].x >> 12;
        int y = m_coins[i].y >> 12;
        int highlight = (m_phase == RESULT_PHASE) ? 1 : v2;
        if (st == COIN_SETTLED)
            highlight = 1;
        if (m_phase != RESULT_PHASE) {
            if (m_coins[i].visible != 0)
                mg_render_sprite_both(s_coin_values_sprites[sprite], x, y, -1, highlight);
        } else {
            if (sprite != 0 && m_coins[i].value != 0)
                mg_render_sprite_both(s_coin_values_sprites[sprite], x, y, -1, highlight);
            if (m_coins[i].collected == 0 && m_coins[i].value != 0)
                mg_draw_big_number(x, y, m_coins[i].value, 0, -1, 0, 0);
        }
    }
}

void dScMgCoin_c::coin_state_settled(int)
{ }

void dScMgCoin_c::coin_state_hop(int index)
{
    m_coins[index].y += m_coins[index].vy;
    m_coins[index].vy += kGravity;
    if (m_coins[index].y < m_coins[index].land_y)
        return;
    m_coins[index].y = m_coins[index].land_y;
    m_coins[index].bounces = m_coins[index].bounces + 1;
    this->caption_trigger();
    if (m_coins[index].value == m_coins[index].bounces) {
        m_coins[index].state = COIN_SETTLED;
        this->popup_spawn(index);
        return;
    }
    m_coins[index].vy = HOP_VY;
    this->kick_block_under_coin(index);
}

void dScMgCoin_c::coin_state_wait_touch(int idx)
{
    int touched;
    int dx, dy;
    int pan;

    if (m_phase != PHASE_PLAY)
        return;

    int slot = g_active_player_slot;
    touched = 0;
    if (g_touch_info[slot].held != 0 && g_touch_info[slot].edge != 0)
        touched = 1;
    if (touched == 0)
        return;

    dx = g_touch_info[g_active_player_slot].x - (m_coins[idx].x >> 12);
    dy = g_touch_info[g_active_player_slot].y - (m_coins[idx].y >> 12);
    if (dx <= -COIN_HIT_HALF || dx >= COIN_HIT_HALF || dy <= -COIN_HIT_HALF || dy >= COIN_HIT_HALF)
        return;

    m_coins[idx].collected = 1;
    if (m_coins[idx].value != 0) {
        m_coins[idx].state = COIN_STATE_HOP;
        m_coins[idx].land_y = m_coins[idx].y;
        m_coins[idx].vy = HOP_VY;
        m_coins[idx].bounces = 0;
        kick_block_under_coin(idx);
        return;
    }

    sparkle_burst(idx);
    m_coins[idx].visible = 0;
    m_phase = PHASE_SETTLE;
    m_countdown = COIN_HIT_DELAY;

    pan = ((m_coins[idx].x >> 12) - COIN_CENTER_X) >> 1;
    if (pan >= COIN_PAN_RANGE)
        pan = COIN_PAN_RANGE;
    if (pan <= -COIN_PAN_RANGE)
        pan = -COIN_PAN_RANGE;
    play_sound_with_track_pan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_BLOCK, COIN_ALL_TRACKS, pan);
    Audio::play_bank2_2_d(NCS_SE_MGT_COIN_WARIO_VO_1);

    m_coins[idx].state = COIN_STATE_SETTLED;
    if (((g_mg_scene != 0) ? g_mg_scene->m_credits : 0) > m_player_score)
        m_won_last = 1;
    else
        m_won_last = 0;
}

void dScMgCoin_c::coin_update_all()
{
    int i;
    for (i = 0; i < COIN_NUM; i++) {
        unsigned char k = this->m_coins[i].state;
        (this->*s_coin_coin_state_table[k].pmf)(i);
    }
}

void dScMgCoin_c::lay_out_coins()
{
    int a[3];
    int b[3];
    int k;
    int col;
    int row;
    int i;

    for (k = 0; k < COIN_NUM_ROWS_EMPTY; k++) {
        a[k] = MG_RAND(COIN_COLS);
    }

    for (k = 0; k < COIN_NUM_ROWS_EMPTY; k++) {
        b[k] = (a[k] + MG_RAND(COIN_COLS - 2) + 1) & (COIN_COLS - 1);
    }

    row = 0;
    col = 0;
    for (i = 0; i < COIN_NUM; i++) {
        m_coins[i].x = (((col << 5) + COIN_CELL_HALF_W) << 12);
        m_coins[i].y = s_coin_row_y[row] << 12;
        col++;
        m_coins[i].placed = 1;
        m_coins[i].visible = 1;
        if (col >= COIN_COLS) {
            col = 0;
            row++;
        }
    }

    m_coins[a[0]].keep_empty = 1;
    m_coins[b[0]].keep_empty = 1;
    m_coins[a[1] + COIN_COLS].keep_empty = 1;
    m_coins[b[1] + COIN_COLS].keep_empty = 1;
    m_coins[a[2] + (COIN_NUM_ROWS_EMPTY - 1) * COIN_COLS].keep_empty = 1;
    m_coins[b[2] + (COIN_NUM_ROWS_EMPTY - 1) * COIN_COLS].keep_empty = 1;
}

void dScMgCoin_c::kick_block_under_coin(int id)
{
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (m_blocks[i].active != 0 && m_blocks[i].state == BLOCK_RESTING && id == m_blocks[i].coin) {
            m_blocks[i].y = m_coins[id].y - FX32_CONST(32);
            m_blocks[i].visible = 1;
            m_blocks[i].state = BLOCK_FALL_IN;
            m_blocks[i].vy = -FX32_CONST(4.5);
            m_blocks[i].delay = 0;
            int pan = ((m_coins[id].x >> 12) - COIN_CENTER_X) >> 1;
            if (pan >= COIN_PAN_RANGE)
                pan = COIN_PAN_RANGE;
            if (pan <= -COIN_PAN_RANGE)
                pan = -COIN_PAN_RANGE;
            play_sound_with_track_pan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_PUNCH, COIN_ALL_TRACKS, pan);
            return;
        }
    }
}

void dScMgCoin_c::draw_blocks()
{
    int i;
    if (m_phase == PHASE_RESULT && m_countdown == 0)
        return;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (m_blocks[i].visible == 0)
            continue;
        {
            unsigned int state = m_blocks[i].state;
            int pos_x = m_blocks[i].x;
            int pos_y = m_blocks[i].y;
            int screen_x, screen_y, priority;
            unsigned short sprite_index;
            screen_x = pos_x >> 12;
            screen_y = pos_y >> 12;
            priority = (state >= BLOCK_DROP_ON_COIN) ? 1 : 0;
            sprite_index = s_coin_block_frame_sprites[m_blocks[i].anim_frame];
            render_oam_both_screens(s_coin_blocks_sprites[sprite_index], screen_x, screen_y, -1, priority, 0);
        }
    }
}

extern "C" void mg_spawn_fx(short state, short timer, FxVec2* pos, FxVec2* vec_a, FxVec2* vec_b);

void dScMgCoin_c::block_state_fall_in(int i)
{
    int old_vy;
    FxVec2 pa;
    FxVec2 pb;

    old_vy = m_blocks[i].vy;
    m_blocks[i].y += old_vy;
    m_blocks[i].vy += FX32_CONST(0.375);

    if (old_vy <= 0 && m_blocks[i].vy >= 0) {
        int v = ((m_blocks[i].x >> 12) - COIN_CENTER_X) >> 1;
        if (v >= COIN_PAN_RANGE)
            v = COIN_PAN_RANGE;
        if (v <= -COIN_PAN_RANGE)
            v = -COIN_PAN_RANGE;
        play_sound_with_track_pan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_COIN, COIN_ALL_TRACKS, v);
    }

    {
        int y = m_blocks[i].y >> 12;
        u8 idx = m_blocks[i].row;
        if (m_blocks[i].vy < 0)
            return;
        if (y <= s_coin_block_fall_row_y[idx] - COIN_BLOCK_FALL_MARGIN)
            return;

        m_blocks[i].state = BLOCK_RESTING;
        m_blocks[i].visible = 0;
        m_blocks[i].active = 0;
        m_score.total++;

        {
            int v1 = m_blocks[i].y;
            int v0 = m_blocks[i].x;
            pb.x = FX32_CONST(108);
            pb.y = -FX32_CONST(128);
            pa.x = v0;
            pa.y = v1;
        }
        mg_spawn_fx(1, COIN_FX_FRAMES, &pa, &pa, &pb);
    }
}

void dScMgCoin_c::block_state_resting(int)
{ }

void dScMgCoin_c::block_state_drop_on_coin(int index)
{
    m_blocks[index].y += m_blocks[index].vy;
    m_blocks[index].vy += FX32_CONST(0.25);
    int row_y = s_coin_block_drop_row_y[m_blocks[index].row];
    if ((m_blocks[index].y >> 12) <= row_y)
        return;
    m_blocks[index].x = m_coins[m_blocks[index].coin].x;
    m_blocks[index].y = row_y << 12;
    m_blocks[index].vy = 0;
    m_blocks[index].vx = 0;
    m_blocks[index].state = BLOCK_RESTING;
    m_blocks[index].visible = 0;
}

void dScMgCoin_c::block_state_wander(int i)
{
    int row;
    int row_y;
    int first;
    int x;
    int j;

    m_blocks[i].x += m_blocks[i].vx;
    m_blocks[i].y += m_blocks[i].vy;
    m_blocks[i].vy += FX32_CONST(0.25);
    block_clamp_to_walls(i);

    row = m_blocks[i].row;
    row_y = s_coin_block_wander_row_y[row] - s_coin_block_wander_row_height[row];
    if ((m_blocks[i].y >> 12) > row_y) {
        m_blocks[i].y = row_y * 0x1000;
        m_blocks[i].vy = 0;
        if (m_blocks[i].vx == 0) {
            if (MG_RAND(COIN_NUM_HOP_SIDES))
                m_blocks[i].vx = FX32_CONST(0.75);
            else
                m_blocks[i].vx = -FX32_CONST(0.75);
        }
    }
    {
        int y = m_blocks[i].y;
        if (y != (row_y << 12))
            return;
    }

    first = (row - COIN_BLOCK_ROW_BASE) * COIN_COLS;
    x = m_blocks[i].x >> 12;
    for (j = 0; j < COIN_COLS; j++) {
        int d = (m_coins[first + j].x >> 12) - x;
        int limit = COIN_HIT_LIMIT;
        if (is_alt_variant() != 0)
            limit = COIN_HIT_LIMIT_ALT;
        if (d <= -COIN_BLOCK_REACH_PX || d >= COIN_BLOCK_REACH_PX)
            continue;
        if (m_coins[first + j].keep_empty != 0)
            continue;
        if (m_coins[first + j].value > limit)
            continue;
        m_coins[first + j].value++;
        m_blocks[i].state = BLOCK_DROP_ON_COIN;
        m_blocks[i].vy = FX32_CONST(0.125);
        m_blocks[i].coin = first + j;
        return;
    }
}

void dScMgCoin_c::block_state_hop_down(int i)
{
    u8 hops;
    int y;
    u8 stage;

    m_blocks[i].x += m_blocks[i].vx;
    m_blocks[i].y += m_blocks[i].vy;
    m_blocks[i].vy += FX32_CONST(0.25);
    block_clamp_to_walls(i);

    hops = m_blocks[i].hops;
    y = m_blocks[i].y >> 12;
    stage = m_blocks[i].stage;
    if (hops != 0) {
        int pan;

        if (y < s_coin_block_hop_row_y[stage] - s_coin_block_hop_row_height[stage])
            return;

        m_blocks[i].vx = s_coin_block_hop_vx[MG_RAND(COIN_NUM_BLOCK_HOPS)];
        m_blocks[i].vy = -FX32_CONST(2.875);
        m_blocks[i].y = (s_coin_block_hop_row_y[stage] - s_coin_block_hop_row_height[stage]) << 12;
        m_blocks[i].hops--;

        pan = ((m_blocks[i].x >> 12) - COIN_CENTER_X) >> 1;
        if (pan >= COIN_PAN_RANGE)
            pan = COIN_PAN_RANGE;
        if (pan <= -COIN_PAN_RANGE)
            pan = -COIN_PAN_RANGE;
        play_sound_with_track_pan(NCS_SEQARC_SYSTEM, NCS_SE_MGM_COIN_BOUNCE, COIN_ALL_TRACKS, pan);

        if (m_blocks[i].hops == 0)
            m_blocks[i].stage++;
        if (m_blocks[i].stage > m_blocks[i].row)
            m_blocks[i].state = BLOCK_WANDER;
    } else {
        unsigned int r;
        m_blocks[i].hops = 1;
        r = MG_RAND(COIN_COLS);
        if (r == 2 || r == 5)
            m_blocks[i].hops++;
    }
}

void dScMgCoin_c::block_state_waiting(int i)
{
    if (m_blocks[i].delay != 0) {
        m_blocks[i].delay--;
        if ((s16)m_blocks[i].delay < 0)
            m_blocks[i].delay = 0;
        return;
    }
    m_blocks[i].state = BLOCK_HOP_DOWN;
    m_blocks[i].hops = 1;
}

void dScMgCoin_c::block_clamp_to_walls(int idx)
{
    if ((m_blocks[idx].x >> 12) < COIN_WALL_MARGIN) {
        m_blocks[idx].x = FX32_CONST(8);
        m_blocks[idx].vx = -m_blocks[idx].vx;
        return;
    }
    if ((m_blocks[idx].x >> 12) > COIN_SCREEN_W - COIN_WALL_MARGIN) {
        m_blocks[idx].x = FX32_CONST(248);
        m_blocks[idx].vx = -m_blocks[idx].vx;
    }
}

void dScMgCoin_c::block_update_all()
{
    int n = 0;
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (m_blocks[i].active != 0) {
            (this->*s_coin_block_state_table[m_blocks[i].state].pmf)(i);
            if (m_blocks[i].state != BLOCK_RESTING)
                n++;
            block_animate(i);
        }
    }
    if (n != 0)
        return;
    m_phase = PHASE_PLAY;
    m_score.running = 1;
    Audio::play_bank2_2_d(NCS_SE_MGM_C_CHANGE);
}

void dScMgCoin_c::block_animate(int index)
{
    m_blocks[index].anim_timer++;
    if (m_blocks[index].anim_timer < s_coin_block_frame_times[m_blocks[index].anim_frame])
        return;
    m_blocks[index].anim_frame++;
    m_blocks[index].anim_frame &= COIN_BLOCK_NUM_FRAMES - 1;
    m_blocks[index].anim_timer = 0;
}

void dScMgCoin_c::spawn_blocks()
{
    int n;
    u8 row = 0;
    int i;
    n = is_alt_variant() != 0 ? COIN_NUM_BLOCKS_ALT : COIN_NUM_BLOCKS;
    for (i = 0; i < n; i++) {
        m_blocks[i].x = ((MG_RAND(COIN_COLS) << 5) + COIN_CELL_HALF_W) << 12;
        m_blocks[i].y = -FX32_CONST(240);
        m_blocks[i].active = 1;
        m_blocks[i].visible = 1;
        m_blocks[i].delay = ((i & 0xf) << 3) + (MG_RAND(16) << 4);
        m_blocks[i].row = row + COIN_BLOCK_ROW_BASE;
        row++;
        if (row >= COIN_NUM_ROWS_EMPTY)
            row = 0;
    }
}

void dScMgCoin_c::reset_round()
{
    int i, j, k, l;
    for (i = 0; i < BLOCK_NUM; i++) {
        m_blocks[i].x = 0;
        m_blocks[i].y = 0;
        m_blocks[i].vx = 0;
        m_blocks[i].vy = 0;
        m_blocks[i].delay = 0;
        m_blocks[i].anim_timer = 0;
        m_blocks[i].row = 0;
        m_blocks[i].state = BLOCK_WAITING;
        m_blocks[i].visible = 0;
        m_blocks[i].active = 0;
        m_blocks[i].anim_frame = 0;
        m_blocks[i].hops = 0;
        m_blocks[i].stage = 0;
        m_blocks[i].coin = 0;
    }

    for (j = 0; j < COIN_NUM; j++) {
        m_coins[j].x = 0;
        m_coins[j].y = 0;
        m_coins[j].state = COIN_STATE_WAIT_TOUCH;
        m_coins[j].placed = 0;
        m_coins[j].visible = 0;
        m_coins[j].value = 0;
        m_coins[j].keep_empty = 0;
        m_coins[j].collected = 0;
    }

    pad_4d00 = 0;
    pad_4d04 = 0;
    m_score.total = 0;
    m_score.shown = 0;
    m_score.tick = 0;
    m_score.running = 0;
    for (k = 0; k < COIN_NUM_SPARKLES; k++) {
        m_sparkles[k].active = 0;
        m_sparkles[k].visible = 0;
    }

    for (l = 0; l < POPUP_NUM; l++) {
        m_popups[l].live = 0;
        m_popups[l].flag = 0;
    }

    m_phase = PHASE_IDLE;
    m_countdown = 0;
    m_won_last = 0;
    pad_51dd = 0;
    pad_51d0 = 0;
    m_caption_latch = 0;
    caption_reset();
    bag_hide();
    m_cleared_all = 0;
}

void dScMgCoin_c::phase_state_result()
{
    if (m_countdown == 0)
        return;
    m_countdown--;
    int slot = g_active_player_slot;
    int touched = 0;
    if (g_touch_info[slot].held != 0 && g_touch_info[slot].edge != 0)
        touched = 1;
    if (touched != 0 && m_countdown <= COIN_COUNT_IN_FRAMES) {
        m_countdown = 0;
        Audio::play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
    } else {
        m_countdown = COIN_COUNT_IN_FRAMES;
    }
    if (m_countdown > 0)
        return;
    m_countdown = 0;
    if (m_cleared_all != 0) {
        free_gfx_slots_by_id(MG_BANNER_PERFECT);
        mg_restore_music();
    }
    mg_set_shared_state(MG_STATE_RESULTS);
    m_prompt_enabled = 0;
}

void dScMgCoin_c::phase_state_score_delay()
{
    if (m_countdown != 0) {
        m_countdown--;
        if (m_countdown < 0)
            m_countdown = 0;
        return;
    }
    if ((g_mg_scene != 0 ? g_mg_scene->m_credits : 0) != 0) {
        m_caption_latch = 0;
        caption_trigger();
    }
    m_countdown = COIN_END_DELAY;
    m_phase = PHASE_RESULT;
}

void dScMgCoin_c::phase_state_settle()
{
    int count;
    int i;
    int j;
    dScMgBase_c* g;

    count = 0;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (m_blocks[i].active) {
            int idx = m_blocks[i].state;
            (this->*s_coin_block_state_table[idx].pmf)(i);
            if (m_blocks[i].state != BLOCK_RESTING)
                count++;
            if (m_blocks[i].visible != 0)
                this->block_animate(i);
        }
    }
    for (j = 0; j < COIN_NUM; j++) {
        if (m_coins[j].state == COIN_STATE_HOP && m_coins[j].placed != 0)
            count++;
    }
    this->coin_update_all();
    this->sparkle_update_all();
    if (count != 0)
        return;

    if (m_countdown != 0) {
        m_countdown -= 1;
        if (m_countdown == COIN_PERFECT_BANNER_AT && m_cleared_all == 0)
            this->caption_finish();
        if (m_countdown == COIN_PERFECT_BANNER_AT && m_cleared_all != 0) {
            mg_show_banner(MG_BANNER_PERFECT, COIN_BANNER_X, -COIN_BANNER_X, -1, -1, MG_BANNER_STYLE_AUTO);
            mg_play_jingle((void*)NCS_BGM_PERFECT);
        }
        if (m_countdown <= 0)
            m_countdown = 0;
        return;
    }
    g = g_mg_scene;
    mg_submit_score(g != 0 ? g->m_credits : 0);
    m_countdown = COIN_RESULT_DELAY;
    m_phase = PHASE_SCORE_DELAY;
}

void dScMgCoin_c::phase_state_play()
{
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (m_blocks[i].active != 0) {
            (this->*s_coin_block_state_table[m_blocks[i].state].pmf)(i);
            this->block_animate(i);
        }
    }
    this->coin_update_all();
    this->sparkle_update_all();
    if (m_phase == PHASE_SETTLE) {
        return;
    }
    {
        int found = 0;
        int j;
        for (j = 0; j < COIN_NUM; j++) {
            if (m_coins[j].value != 0) {
                if (m_coins[j].collected == 0) {
                    found++;
                    break;
                }
            }
        }
        if (found != 0) {
            return;
        }
    }
    m_phase = PHASE_SETTLE;
    m_countdown = COIN_HIT_DELAY;
    m_cleared_all = 1;
    {
        int t;
        dScMgBase_c* g = g_mg_scene;
        if (g != 0) {
            t = g->m_credits;
        } else {
            t = 0;
        }
        if (t > m_player_score) {
            m_won_last = 1;
        } else {
            m_won_last = 0;
        }
    }
}

void dScMgCoin_c::phase_state_intro()
{
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    block_update_all();
}

void dScMgCoin_c::phase_state_idle()
{ }

void dScMgCoin_c::start_round(int arg)
{
    if (m_won_last != 0) {
        m_wins += 1;
    } else {
        m_wins = 0;
    }
    m_credits = 0;
    m_credits_shown = m_credits;
    this->reset_round();
    free_gfx_slots_by_id(MG_BANNER_NONE);
    this->lay_out_coins();
    this->caption_show();
    this->bag_show();
    m_player_score = mg_get_top_record();
    m_phase = PHASE_IDLE;
}

int dScMgCoin_c::render()
{
    this->draw_score_player();
    this->draw_score_rival();
    this->draw_result_prompt();
    this->draw_blocks();
    this->caption_draw();
    this->bag_draw();
    this->sparkle_draw_all();
    this->draw_result_numbers();
    this->draw_coin_values();
    this->popup_draw_all();
    return 1;
}

int dScMgCoin_c::behavior()
{
    int idx = m_phase;
    (this->*s_coin_phase_state_table[idx].pmf)();
    this->caption_update();
    this->bag_update();
    this->popup_update_all();
    this->score_update();
    return 1;
}

int dScMgCoin_c::init_resources()
{
    void *a, *b, *d;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    a = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN);
    decompress_lz16(a, (void*)((int)G2_GetBG3CharPtr() + COIN_BG3_CHAR_OFFSET));
    deallocate(a);

    a = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN);
    GX_LoadBGPltt(a, COIN_BG_PLTT_OFFSET, COIN_BG_PLTT_BYTES);
    deallocate(a);

    a = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_UP_NSC_BIN);
    GX_LoadBG3Scr(a, 0, COIN_SCREEN_BYTES);
    deallocate(a);

    b = load_file(ASSET_D_2D_MG_WRECKING_CREW_NCG_BIN);
    a = load_file(ASSET_D_2D_MG_WRECKING_CREW_NCL_BIN);
    decompress_lz16(b, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(a, 0, COIN_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(COIN_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    d = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN);
    decompress_lz16(d, ((char*)G2S_GetBG3CharPtr() + COIN_BG3_CHAR_OFFSET));
    deallocate(d);

    d = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN);
    GXS_LoadBGPltt(d, COIN_BG_PLTT_OFFSET, COIN_BG_PLTT_BYTES);
    deallocate(d);

    d = load_file(ASSET_D_2D_MG_BG_WRECKING_CREW_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(d, 0, COIN_SCREEN_BYTES);
    deallocate(d);

    decompress_lz16(b, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(a, 0, COIN_OBJ_PLTT_BYTES);
    deallocate(b);
    deallocate(a);

    m_credits = 0;
    m_credits_shown = m_credits;
    g_frame_step = 1;
    this->reset_round();
    this->lay_out_coins();
    this->caption_show();
    this->bag_show();
    m_wins = 0;
    m_unused_mode = 2;
    mg_set_top_screen_y_offset(COIN_TOP_SCREEN_Y_OFFSET);
    m_player_score = mg_get_top_record();
    m_run_during_fade = 1;
    return 1;
}

inline dScMgCoin_c::dScMgCoin_c()
{
    random_state_seed(&m_seed, 1);
}

void* d_sc_mg_coin_c_class_init()
{
    return new dScMgCoin_c;
}

BaseSpawnInfo<void> g_profile_mg_coin = { d_sc_mg_coin_c_class_init, 0x17a, 0x17a };

extern "C" {
extern const unsigned char s_coin_caption_blink_times[2] = { 7, 9 };
extern const unsigned char s_coin_caption_blink_sprites[2] = { 2, 1 };
extern const u8 s_coin_caption_count_in_sprites[4] = { 3, 4, 5, 6 };
extern const u16 s_coin_block_frame_sprites[4] = { 0, 1, 2, 1 };
extern const unsigned char s_coin_caption_loop_sprites[8] = { 7, 8, 9, 8, 9, 8, 9, 8 };
extern const unsigned char s_coin_caption_loop_times[8] = { 10, 60, 7, 45, 6, 7, 6, 3 };
extern const u16 s_coin_block_frame_times[4] = { 10, 8, 6, 8 };
extern const u16 s_coin_sparkle_angles[4] = { 0xb000, 0xd000, 0x9000, 0xf000 };
extern const u16 s_coin_caption_count_in_times[4] = { 30, 3, 10, 60 };
extern const int s_coin_bag_hop_vx[2] = { 0xc00, -0xc00 };
extern const int s_coin_block_hop_vx[3] = { 0, 0xc00, -0xc00 };
extern const int s_coin_row_y[3] = { 48, 112, 176 };
extern const int s_coin_popup_y[3] = { -168, -108, -48 };
extern const int s_coin_bag_row_top_y[6] = { -168, -108, -48, 48, 112, 176 };
extern const int s_coin_bag_row_height[6] = { 18, 18, 18, 26, 26, 26 };
extern const int s_coin_block_hop_row_y[6] = { -168, -108, -48, 48, 112, 176 };
extern const int s_coin_block_hop_row_height[6] = { 16, 16, 16, 24, 24, 24 };
extern const int s_coin_block_wander_row_y[6] = { -168, -108, -48, 48, 112, 176 };
extern const int s_coin_block_wander_row_height[6] = { 16, 16, 16, 24, 24, 24 };
extern const int s_coin_block_drop_row_y[6] = { -168, -108, -48, 48, 112, 176 };
extern const int s_coin_block_fall_row_y[6] = { -168, -108, -48, 48, 112, 176 };
extern const int s_coin_sparkle_spawn_offsets[8] = { -4, -4, 4, -4, -4, 4, 4, 4 };
}
