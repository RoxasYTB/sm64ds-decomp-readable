enum DScMgCupCAssetId {
    ASSET_D_2D_MG_BG_CUP2_1_NSC_BIN = 0x0029,
    ASSET_D_2D_MG_BG_CUP2_2_NSC_BIN = 0x002a,
    ASSET_D_2D_MG_BG_CUP_NCG_BIN = 0x002b,
    ASSET_D_2D_MG_BG_CUP_NCL_BIN = 0x002c,
    ASSET_D_2D_MG_CUP_NCG_BIN = 0x00c5,
    ASSET_D_2D_MG_CUP_NCL_BIN = 0x00c6
};

#define CUP_NUM_CUPS         3
#define CUP_FX_POOL_SIZE     32
#define CUP_FX_FRAMES_PER_ROW 6
#define CUP_FX_RISE          6
#define CUP_FX_FRAME_DELAY   3
#define CUP_FX_FIRST_FRAME   5
#define CUP_FX_FIRST_FRAME_ROW1 7
#define CUP_NO_REVEAL        0xff
#define CUP_OAM_LIST_END     0xffff
#define CUP_HIT_RIGHT        0x10
#define CUP_HIT_LEFT         0x28
#define CUP_HIT_BELOW        0x18
#define CUP_HIT_ABOVE        0x20
#define CUP_SHUFFLE_VOLUME_MAX 0x1f4
#define CUP_SHUFFLE_LIFT     FX32_CONST(20)
#define CUP_DELAY_HALF_S     30
#define CUP_DELAY_1S         60
#define CUP_DELAY_2_5S       150
#define CUP_NUM_SHUFFLE_OFFSETS 8
#define CUPFX_KIND_SPARKLE   2
#define CUP_ANIM_SHOW_FILLED     3
#define CUP_BUTTON_ROW_Y 0xa0
#define CUP_ANIM_RAISED_EMPTY    1
#define CUP_ANIM_REVEAL_EMPTY    2
#define CUP_ANIM_RAISED_FILLED   4
#define CUP_ANIM_REVEAL_FILLED   5
#define CUP_ANIM_WIN             6
#define CUP_CONTENT_SECOND       2
#define CUP_OAM_COLOR_FIRST      3
#define CUP_OAM_COLOR_SECOND     4
#define CUP_FAKEOUT_ROW          7
#define CUP_SWAP_GAP_RANGE       24
#define CUP_MAX_SCRIPTED_SCORE   10
#define CUP_RANDOM_ROWS          5
#define CUP_RANDOM_ROW_BASE      5
#define CUP_TWO_CONTENT_SCORE    3
#define CUP_START_STOCK          2
#define CUP_BANNER_X             0x80
#define CUP_WHERE_BANNER_Y       0x38
#define CUP_LEVEL_BANNER_Y       0xa0
#define CUP_HINT_X               0x92
#define CUP_HINT_Y               0x20
#define CUP_HINT_SECOND_FRAME    4
#define CUP_TALLY_X              0xe0
#define CUP_TALLY_Y              0x14
#define CUP_BG2_PRIORITY         3
#define CUP_BG_CHAR_OFFSET       0x4000
#define CUP_BG_PLTT_OFFSET       0x60
#define CUP_BG_PLTT_BYTES        0x1a0
#define CUP_OBJ_PLTT_BYTES       0xa0

#include "minigame/cup_shuffle.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_shared.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_coprocessor.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define CUP_SETUP           0
#define CUP_PREPARE_SHUFFLE 1
#define CUP_SHUFFLE         2
#define CUP_WAIT_FOR_INPUT  3
#define CUP_SELECT          4
#define CUP_RESULT          5
#define CUP_FINISH          6
#define CUP_IDLE            7

typedef struct {
    u8 swaps;
    u8 lo : 4;
    u8 hi : 4;
} RoundRow;

struct RestPos {
    s32 x, y;
};

struct IdxPair {
    s32 a, b;
};

typedef void (dScMgCup_c::*PMF)();

struct AnimStep {
    OamEntry* list;
    int ticks;
};

struct OamEntry;
#include "engine/render/sprite_oam.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

extern "C" {
struct OamEntry;
extern int s_cup_fx_scales[];
extern unsigned char s_cup_fx_frame_sprites[];
extern OamEntry* s_cup_fx_sprites[];
extern int
oam_render8_d_s_mg_cup(int show_value, struct OamEntry* attr, int a, int b, int c, int d, int e, int f);
extern int mg_render_sub_sprite_scaled(
        void* attr, int x, int y, int palette, int priority, int scale, unsigned short rotation
);
extern RoundRow s_cup_round_table[];
extern s16 s_cup_shuffle_speeds[];
extern IdxPair s_cup_swap_first[];
extern RestPos s_cup_home_positions[];
extern void mg_set_shared_state(int state);
extern void mg_submit_score(int self);
extern void free_gfx_slots_by_id(int arg);
struct CupShuffleOffset {
    s8 x, y;
};
extern CupShuffleOffset s_cup_shuffle_offsets[];
void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
void mg_draw_stock_counter(int count, int as_icons);
void mg_draw_score_tally(void* a, int b, int c, int d);
OamEntry s_cup_select_hud_sprite[3] = {
    { 0x00e8, 0x41e5, 0x35b6, 0x0000 },
    { 0x40f8, 0x41dd, 0x35fc, 0x0000 },
    { 0x4000, 0x81e1, 0x35d8, 0xffff },
};
extern PMF s_cup_state_table[];
extern AnimStep* s_cup_anim_table[];
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern int g_frame_step;
extern unsigned int load_compressed_file_at(int, void*);
extern void* load_file(int);
}
int cup_fx_find_free(CupShuffleFx* fx, int kind, int x, int y);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);
void cup_fx_move_for_cup(CupShuffleFx* fx, int cup_no, int dx, int dy);
int cup_fx_spawn(CupShuffleFx* fx, int kind, int x, int y, signed char cup_no);
void cup_fx_draw_for_cup(CupShuffleFx* fx, int cup_no);
void cup_fx_update_all(CupShuffleFx* fx);
void cup_fx_clear_all(CupShuffleFx* fx);

#pragma defer_codegen off

dScMgCup_c::~dScMgCup_c()
{ }

CupShuffleFx::~CupShuffleFx()
{ }

int cup_fx_find_free(CupShuffleFx* fx, int, int, int)
{
    int slot;
    for (slot = 0; slot < CUP_FX_POOL_SIZE; slot++) {
        if (fx[slot].active == 0)
            break;
    }
    return slot;
}

void cup_fx_move_for_cup(CupShuffleFx* fx, int cup_no, int dx, int dy)
{
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active != 0 && cup_no == fx[i].cup_no)
            fx[i].move(dx, dy);
    }
}

int cup_fx_spawn(CupShuffleFx* fx, int kind, int x, int y, signed char cup_no)
{
    int slot = cup_fx_find_free(fx, kind, x, y);
    if (slot >= 0 && slot < CUP_FX_POOL_SIZE) {
        fx[slot].init(kind, x, y, cup_no);
        return slot;
    }
    return -1;
}

void cup_fx_draw_for_cup(CupShuffleFx* fx, int cup_no)
{
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active != 0 && cup_no == fx[i].cup_no)
            fx[i].draw_self();
    }
}

void cup_fx_update_all(CupShuffleFx* fx)
{
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active)
            fx[i].refresh_frame();
    }
}

void cup_fx_clear_all(CupShuffleFx* fx)
{
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++)
        fx[i].active = 0;
}

void CupShuffleFx::move(int dx, int dy)
{
    if (kind != 1)
        return;
    x += dx;
    y += dy;
}

void CupShuffleFx::draw_self()
{
    int frame_index = frame + row * CUP_FX_FRAMES_PER_ROW;
    g_oam::render(
            1,
            s_cup_fx_sprites[s_cup_fx_frame_sprites[frame_index]],
            x >> 12,
            y >> 12,
            -1,
            -1,
            s_cup_fx_scales[frame_index],
            0
    );
}

void CupShuffleFx::refresh_frame()
{
    x += vx;
    y += vy;
    if (row != 0)
        y -= CUP_FX_RISE;
    if (dec_if_above0_byte(&delay))
        return;
    delay = CUP_FX_FRAME_DELAY;
    frame -= 1;
    if (frame < 0)
        active = 0;
}

void CupShuffleFx::init(int kind, int x, int y, s8 cup_no)
{
    if (kind == CUPFX_KIND_SPARKLE) {
        this->kind = 0;
        row = 1;
    } else {
        this->kind = (u8)kind;
        row = 0;
    }
    this->cup_no = cup_no;
    active = 1;
    this->x = x;
    this->y = y;
    vx = 0;
    vy = 0;
    if (row != 0)
        frame = CUP_FX_FIRST_FRAME_ROW1;
    else
        frame = CUP_FX_FIRST_FRAME;
    delay = CUP_FX_FRAME_DELAY;
}

void dScMgCup_c::play_anim_sound(int anim, int frame, int cup_no)
{
    if (anim == CUP_ANIM_WIN) {
        if (frame == 4) {
            play_bank2_at_screen_x(NCS_SE_MGS_YGENKI, m_cup[cup_no].x);
        } else if (frame == 5 || frame == 0xb) {
            play_bank2_at_screen_x(NCS_SE_MGS_YKJUMP, m_cup[cup_no].x);
        }
    }
    if (anim == CUP_ANIM_REVEAL_FILLED && frame == 6 && cup_no == m_reveal_cup) {
        play_bank2_at_screen_x(NCS_SE_MGS_YFALL, m_cup[cup_no].x);
    }
    if (anim != CUP_ANIM_RAISED_EMPTY && anim != CUP_ANIM_RAISED_FILLED)
        return;
    if (frame != 4)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGS_GOTORI);
}

void dScMgCup_c::draw_oam_list(OamEntry* list, int x, int y, int scale, int cup_content)
{
    GXOamAttr* entry;
    int content;
    int screen_x;
    int screen_y;

    entry = (GXOamAttr*)list;
    screen_x = x >> 12;
    screen_y = y >> 12;
    content = cup_content;
    scale = FX_Inv(scale);

    for (;;) {
        GXOamAttr* oam = (GXOamAttr*)mg_render_sub_sprite_scaled(entry, screen_x, screen_y, -1, -1, scale, 0);
        if (oam != 0) {
            if (content == CUP_CONTENT_SECOND) {
                if (entry->c_param == CUP_OAM_COLOR_FIRST) {
                    oam->c_param = CUP_OAM_COLOR_SECOND;
                }
            }
        }
        if (entry->attr3 == CUP_OAM_LIST_END)
            break;
        entry++;
    }
}

void dScMgCup_c::update_anim(int cup_index)
{
    if (m_reveal_requested[cup_index] == 0) {
        if (m_cup_contents[cup_index] != 0)
            m_anim[cup_index] = CUP_ANIM_RAISED_FILLED;
        else
            m_anim[cup_index] = CUP_ANIM_RAISED_EMPTY;
    } else if (m_cup_contents[cup_index] != 0) {
        m_anim[cup_index] = CUP_ANIM_REVEAL_FILLED;
        if (m_reveal_cup == CUP_NO_REVEAL && m_correct != 1)
            m_reveal_cup = cup_index;
    } else {
        m_anim[cup_index] = CUP_ANIM_REVEAL_EMPTY;
    }
    m_frame[cup_index] = 0;
    m_tick[cup_index] = 0;
}

void dScMgCup_c::setup_swap()
{
    u32 rnd = random_int_internal(&g_actor_rng.value);
    u32 bits = rnd >> 0x10;
    int speed_index;
    int swap_pair;

    if (bits & 1) {
        speed_index = s_cup_round_table[m_round_row].hi;
    } else {
        speed_index = s_cup_round_table[m_round_row].lo;
    }

    speed_index = speed_index * 2;
    if (bits & 2)
        speed_index += 1;

    m_shuffle_speed = s_cup_shuffle_speeds[speed_index];

    swap_pair = (rnd >> 24) % CUP_NUM_CUPS;
    m_swap_slot_a = s_cup_swap_first[swap_pair].a;
    m_swap_slot_b = s_cup_swap_first[swap_pair].b;

    m_mid.x = (s_cup_home_positions[m_swap_slot_b].x + s_cup_home_positions[m_swap_slot_a].x) / 2;
    m_mid.y = (s_cup_home_positions[m_swap_slot_b].y + s_cup_home_positions[m_swap_slot_a].y) / 2;
    m_half_x = m_mid.x - s_cup_home_positions[m_swap_slot_a].x;
    m_shuffle_angle = 0;

    if ((m_round_row == CUP_FAKEOUT_ROW && m_swaps_remaining == m_fake_out_at)
        || (m_round_row >= CUP_FAKEOUT_ROW && (((u32)random_int_internal(&g_actor_rng.value) >> 16) & 7) == 0
        ))
        m_fake_out = 1;
    else
        m_fake_out = 0;
}

void dScMgCup_c::run_idle()
{ }

void dScMgCup_c::state_finish()
{
    m_timer -= 1;
    if (m_timer > 0)
        return;
    if (m_correct != 0) {
        if (m_hud_score < MG_COUNTER_MAX)
            m_hud_score += 1;
        if (m_hud_score > m_best_hud_score)
            m_best_hud_score = m_hud_score;
        mg_set_shared_state(MG_STATE_ROUND_CLEAR);
        m_state = CUP_IDLE;
    } else {
        if (m_credits > 0) {
            start_round(-1);
        } else {
            mg_set_shared_state(MG_STATE_GAME_OVER);
            m_state = CUP_IDLE;
        }
    }
}

void dScMgCup_c::run_result()
{
    int score;
    int i;

    m_timer = m_timer - 1;
    if (m_timer > 0)
        return;
    for (i = 0; i < CUP_NUM_CUPS; i++) {
        if (m_reveal_requested[i] == 0) {
            m_reveal_requested[i] = 1;
            update_anim(i);
        }
    }
    score = m_hud_score;
    if (m_correct != 0) {
        m_timer = CUP_DELAY_1S;
        m_model.play_cheer();
        score++;
    } else {
        sub_credits(1);
        if (m_credits > 0) {
            m_timer = CUP_DELAY_2_5S;
            m_model.play_miss();
        } else {
            m_timer = CUP_DELAY_HALF_S;
            m_model.play_lose();
        }
        sound_play_bank2_2_d(NCS_SE_MGM_HERU_HEART);
    }
    mg_submit_score(score);
    m_state = CUP_FINISH;
    m_prompt_enabled = 0;
}

void dScMgCup_c::state_select()
{
    int touch_pressed = 0;
    unsigned int player_slot = g_active_player_slot;
    int cup_no;
    unsigned char touch_x;
    unsigned char touch_y;
    TouchSample* touch;

    if (g_touch_info[player_slot].held != 0 && g_touch_info[player_slot].edge != 0)
        touch_pressed = 1;
    if (touch_pressed == 0)
        return;

    touch = &g_touch_info[player_slot];
    touch_x = touch->x;
    touch_y = touch->y;

    for (cup_no = 0; cup_no < CUP_NUM_CUPS; cup_no++) {
        int dx = touch_x - (m_cup[cup_no].x >> 12);
        int dy = touch_y - (m_cup[cup_no].y >> 12);
        if (dx > CUP_HIT_RIGHT || dx < -CUP_HIT_LEFT || dy > CUP_HIT_BELOW || dy < -CUP_HIT_ABOVE)
            continue;

        m_reveal_requested[cup_no] = 1;
        update_anim(cup_no);

        if (m_target_content == m_cup_contents[cup_no]) {
            m_correct = 1;
            m_anim[cup_no] = CUP_ANIM_WIN;
        } else {
            m_correct = 0;
        }

        m_state = CUP_RESULT;
        m_timer = CUP_DELAY_1S;
        free_gfx_slots_by_id(MG_BANNER_NONE);

        {
            unsigned int current_player_slot = g_active_player_slot;
            unsigned char locked_touch_y = g_touch_info[current_player_slot].y;
            unsigned char locked_touch_x = g_touch_info[current_player_slot].x;
            m_model.m_touch_locked = 1;
            m_model.m_touch_x = locked_touch_x;
            m_model.m_touch_y = locked_touch_y;
        }
        Audio::play_bank2_2_d(NCS_SE_MGS_SITAHIT);
        return;
    }
}

void dScMgCup_c::state_wait_for_input()
{
    m_timer -= 1;
    if (m_timer > 0)
        return;
    mg_show_banner(MG_BANNER_WHERE, CUP_BANNER_X, CUP_WHERE_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    m_state = CUP_SELECT;
}

void dScMgCup_c::state_shuffle()
{
    int old_x, old_y;

    {
        int absoluteSpeed = m_shuffle_speed;
        int volume;
        if (absoluteSpeed < 0)
            absoluteSpeed = -absoluteSpeed;
        volume = (absoluteSpeed * FX32_CONST(0.1220703125)) / FX32_CONST(1);
        if (volume >= CUP_SHUFFLE_VOLUME_MAX)
            volume = CUP_SHUFFLE_VOLUME_MAX;
        m_shuffle_sound = sound_keep_looping_with_track_params(
                m_shuffle_sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_HIKIZUR, 2, 0, volume, 0, 0
        );
    }

    m_shuffle_angle += m_shuffle_speed;

    {
        s16 speed = m_shuffle_speed;
        if ((speed >= 0 && m_shuffle_angle >= DEG(180)) || (speed < 0 && m_shuffle_angle <= DEG(180))) {
            m_shuffle_angle = DEG(180);
        }
    }

    {
        int slot = m_cup_at_slot[m_swap_slot_a];
        int cosine = FX_CosIdx(m_shuffle_angle >> 4);
        old_x = m_cup[slot].x;
        old_y = m_cup[slot].y;
        m_cup[slot].x = m_mid.x - FX_MUL(cosine, m_half_x);
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_a];
        m_cup[slot].y = m_mid.y - FX_MUL(FX_SinIdx(m_shuffle_angle >> 4), CUP_SHUFFLE_LIFT);
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_a];
        m_cup_scale[slot] = ((m_cup[slot].y - m_mid.y) >> 7) + FX32_ONE;
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_a];
        cup_fx_move_for_cup(m_fx, (u8)(s8)slot, m_cup[slot].x - old_x, m_cup[slot].y - old_y);
    }

    {
        int slot = m_cup_at_slot[m_swap_slot_b];
        int cosine = FX_CosIdx(m_shuffle_angle >> 4);
        old_x = m_cup[slot].x;
        old_y = m_cup[slot].y;
        m_cup[slot].x = m_mid.x + FX_MUL(cosine, m_half_x);
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_b];
        m_cup[slot].y = m_mid.y + FX_MUL(FX_SinIdx(m_shuffle_angle >> 4), CUP_SHUFFLE_LIFT);
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_b];
        m_cup_scale[slot] = ((m_cup[slot].y - m_mid.y) >> 7) + FX32_ONE;
    }
    {
        int slot = m_cup_at_slot[m_swap_slot_b];
        cup_fx_move_for_cup(m_fx, (u8)(s8)slot, m_cup[slot].x - old_x, m_cup[slot].y - old_y);
    }

    {
        u16 angle = m_shuffle_angle;
        if (angle == DEG(180)) {
            int cup_b = m_cup_at_slot[m_swap_slot_b];
            int cup_a = m_cup_at_slot[m_swap_slot_a];
            m_cup_at_slot[m_swap_slot_a] = cup_b;
            m_cup_at_slot[m_swap_slot_b] = cup_a;
            m_swaps_remaining -= 1;
            if (m_swaps_remaining == 0) {
                m_timer = CUP_DELAY_HALF_S;
                m_state = CUP_WAIT_FOR_INPUT;
            } else {
                u32 delay_roll = random_int_internal(&g_actor_rng.value);
                m_timer = (delay_roll >> 8) % CUP_SWAP_GAP_RANGE + 1;
                m_state = CUP_PREPARE_SHUFFLE;
            }
        } else if (m_fake_out != 0) {
            s16 speed = m_shuffle_speed;
            if ((speed >= 0 && angle >= DEG(120)) || (speed < 0 && angle <= DEG(240))) {
                speed = -speed;
                m_shuffle_speed = speed;
                m_shuffle_angle = m_shuffle_angle + DEG(180);
                {
                    int cup_b = m_cup_at_slot[m_swap_slot_b];
                    int cup_a = m_cup_at_slot[m_swap_slot_a];
                    m_cup_at_slot[m_swap_slot_a] = cup_b;
                    m_cup_at_slot[m_swap_slot_b] = cup_a;
                }
                m_fake_out = 0;
            }
        }
    }

    if (m_sparkle_shuffles != 0) {
        int effect_tick = m_timer;
        if ((effect_tick & 3) == 0) {
            int effect_offset_index;
            {
                int slot = m_cup_at_slot[m_swap_slot_a];
                effect_offset_index = (effect_tick >> 2) & (CUP_NUM_SHUFFLE_OFFSETS - 1);
                cup_fx_spawn(
                        m_fx,
                        CUPFX_KIND_SPARKLE,
                        m_cup[slot].x + (s_cup_shuffle_offsets[effect_offset_index].x << 12),
                        m_cup[slot].y + (s_cup_shuffle_offsets[effect_offset_index].y << 12),
                        slot
                );
            }
            {
                int slot = m_cup_at_slot[m_swap_slot_b];
                cup_fx_spawn(
                        m_fx,
                        CUPFX_KIND_SPARKLE,
                        m_cup[slot].x + (s_cup_shuffle_offsets[effect_offset_index].x << 12),
                        m_cup[slot].y + (s_cup_shuffle_offsets[effect_offset_index].y << 12),
                        slot
                );
            }
        }
    } else {
        int effect_tick = m_timer;
        if (effect_tick & 1) {
            int effect_offset_index;
            {
                int slot = m_cup_at_slot[m_swap_slot_a];
                effect_offset_index = (effect_tick >> 1) & (CUP_NUM_SHUFFLE_OFFSETS - 1);
                cup_fx_spawn(
                        m_fx,
                        1,
                        m_cup[slot].x + (s_cup_shuffle_offsets[effect_offset_index].x << 12),
                        m_cup[slot].y + (s_cup_shuffle_offsets[effect_offset_index].y << 12),
                        slot
                );
            }
            {
                int slot = m_cup_at_slot[m_swap_slot_b];
                cup_fx_spawn(
                        m_fx,
                        1,
                        m_cup[slot].x + (s_cup_shuffle_offsets[effect_offset_index].x << 12),
                        m_cup[slot].y + (s_cup_shuffle_offsets[effect_offset_index].y << 12),
                        slot
                );
            }
        }
        if ((m_timer & 3) == 0) {
            {
                int slot = m_cup_at_slot[m_swap_slot_a];
                cup_fx_spawn(m_fx, 0, m_cup[slot].x - FX32_CONST(14), m_cup[slot].y + FX32_CONST(28), slot);
            }
            {
                int slot = m_cup_at_slot[m_swap_slot_b];
                cup_fx_spawn(m_fx, 0, m_cup[slot].x - FX32_CONST(14), m_cup[slot].y + FX32_CONST(28), slot);
            }
        }
    }

    m_timer += 1;
}

void dScMgCup_c::state_prepare_shuffle()
{
    m_timer--;
    if (m_timer > 0)
        return;
    setup_swap();
    if (m_sparkle_shuffles != 0)
        m_sparkle_shuffles--;
    m_state = CUP_SHUFFLE;
}

void dScMgCup_c::state_setup()
{
    int cup_index;
    int score;
    unsigned int rnd;
    unsigned int randomUpper;
    unsigned int roundRow;
    unsigned int fake_out_swap;

    m_timer--;
    if (m_timer > 0) {
        return;
    }

    for (cup_index = 0; cup_index < CUP_NUM_CUPS; cup_index++) {
        m_reveal_requested[cup_index] = 0;
        update_anim(cup_index);
    }

    score = m_hud_score;
    if (score < CUP_MAX_SCRIPTED_SCORE) {
        m_round_row = (unsigned char)score;
    } else {
        rnd = random_int_internal(&g_actor_rng.value);
        randomUpper = rnd >> 16;
        roundRow = (randomUpper % CUP_RANDOM_ROWS) + CUP_RANDOM_ROW_BASE;
        m_round_row = (unsigned char)roundRow;
    }

    m_swaps_remaining = s_cup_round_table[m_round_row].swaps;

    if (score > CUP_TWO_CONTENT_SCORE) {
        rnd = random_int_internal(&g_actor_rng.value);
        if (rnd & 1) {
            m_target_content = 1;
        } else {
            m_target_content = CUP_CONTENT_SECOND;
        }
    } else if (score == CUP_TWO_CONTENT_SCORE) {
        m_target_content = CUP_CONTENT_SECOND;
    }

    m_sparkle_shuffles = 0;
    m_correct = 0;
    m_state = CUP_PREPARE_SHUFFLE;
    m_timer = CUP_DELAY_HALF_S;
    m_reveal_cup = CUP_NO_REVEAL;
    m_shuffle_sound = 0;
    free_gfx_slots_by_id(MG_BANNER_NONE);

    rnd = random_int_internal(&g_actor_rng.value);
    fake_out_swap = (rnd % 10) + 1;
    m_fake_out_at = (unsigned char)fake_out_swap;

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
}

void dScMgCup_c::on_new_record()
{
    m_model.play_cheer();
}

void dScMgCup_c::start_round(int msg)
{
    int i;

    if (msg == MG_STATE_RETRY_PROMPT || msg == MG_STATE_GAME_OVER) {
        if (msg == MG_STATE_RETRY_PROMPT) {
            m_hud_score = 0;
        } else {
            m_hud_score = 0;
            mg_submit_score(m_hud_score);
        }
        m_credits = CUP_START_STOCK;
        m_credits_shown = m_credits;
        m_cup_contents[0] = 1;
        m_cup_contents[1] = 0;
        if (m_hud_score >= CUP_TWO_CONTENT_SCORE) {
            m_cup_contents[2] = CUP_CONTENT_SECOND;
        } else {
            m_cup_contents[2] = 0;
        }
        m_target_content = 1;
    } else if (msg == MG_STATE_ROUND_CLEAR) {
        m_credits = CUP_START_STOCK;
        m_credits_shown = m_credits;
        if (m_hud_score == CUP_TWO_CONTENT_SCORE) {
            m_cup_contents[0] = 1;
            m_cup_contents[1] = 0;
            m_cup_contents[2] = CUP_CONTENT_SECOND;
        }
    }

    for (i = 0; i < CUP_NUM_CUPS; i++) {
        if (m_cup_contents[i] != 0) {
            m_anim[i] = CUP_ANIM_SHOW_FILLED;
        } else {
            m_anim[i] = 0;
        }
        m_frame[i] = 0;
        m_tick[i] = 0;
    }

    m_timer = CUP_DELAY_1S;
    m_state = CUP_SETUP;
    m_model.m_touch_locked = 0;
    m_model.reset_pose();

    m_level = m_hud_score;
    if (m_level > FX32_CONST(2.4409179688)) {
        m_level = FX32_CONST(2.4409179688);
    }
    mg_show_banner(MG_BANNER_LEVEL, CUP_BANNER_X, CUP_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

s32 dScMgCup_c::render()
{
    int order[3];
    int initial_slot;
    int limit;
    int sort_index;
    int current_cup;
    int next_cup;
    int draw_index;
    int cup_no;

    for (initial_slot = 0; initial_slot < CUP_NUM_CUPS; initial_slot++) {
        order[initial_slot] = initial_slot;
    }

    for (limit = CUP_NUM_CUPS; limit > 1; limit--) {
        for (sort_index = 0; sort_index < limit - 1; sort_index++) {
            next_cup = order[sort_index + 1];
            current_cup = order[sort_index];
            if (m_cup[current_cup].y < m_cup[next_cup].y) {
                order[sort_index] = next_cup;
                order[sort_index + 1] = current_cup;
            }
        }
    }

    for (draw_index = 0; draw_index < CUP_NUM_CUPS; draw_index++) {
        cup_no = order[draw_index];
        cup_fx_draw_for_cup(m_fx, (char)cup_no);
        draw_oam_list(
                s_cup_anim_table[m_anim[cup_no]][m_frame[draw_index]].list,
                m_cup[cup_no].x,
                m_cup[cup_no].y,
                m_cup_scale[cup_no],
                m_cup_contents[cup_no]
        );
    }

    if (m_state == CUP_SELECT || m_state == CUP_RESULT) {
        hud_render_sprite(
                s_cup_select_hud_sprite,
                CUP_HINT_X,
                CUP_HINT_Y,
                (m_target_content == CUP_CONTENT_SECOND) ? CUP_HINT_SECOND_FRAME : -1,
                -1
        );
    }

    mg_draw_stock_counter(m_credits, 1);
    draw_score_tally(CUP_TALLY_X, CUP_TALLY_Y, 1);
    m_model.draw_self();
    return 1;
}

s32 dScMgCup_c::behavior()
{
    int cup_index;
    (this->*s_cup_state_table[m_state])();
    for (cup_index = 0; cup_index < CUP_NUM_CUPS; cup_index++) {
        AnimStep* frame = &s_cup_anim_table[m_anim[cup_index]][m_frame[cup_index]];
        int frame_duration = frame->ticks;
        if (frame_duration != 0) {
            m_tick[cup_index] += 1;
            if (m_tick[cup_index] >= frame_duration) {
                m_tick[cup_index] = 0;
                m_frame[cup_index] += 1;
                play_anim_sound(m_anim[cup_index], m_frame[cup_index], cup_index);
            }
        }
    }
    cup_fx_update_all(m_fx);
    m_model.refresh_frame();
    return 1;
}

s32 dScMgCup_c::init_resources()
{
    void* file;

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    camera_init_presenter_view(&m_camera);
    if (m_model.load() == 0)
        return 0;

    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x1000,
            GX_BG_CHARBASE_0x14000,
            GX_BG_EXTPLTT_23
    );
    G2S_BG0Mosaic(false);
    G2S_SetBG0Priority(0);
    set_sub_bg0_offset(0, 0);

    g_sub_screen_layers |= DISPLAY_LAYER_BG0;
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x14000
    );
    G2S_BG2Mosaic(false);
    G2S_SetBG2Priority(CUP_BG2_PRIORITY);
    set_sub_bg2_offset(0, 0);

    g_sub_screen_layers |= DISPLAY_LAYER_BG2;

    load_compressed_file_at(ASSET_D_2D_MG_BG_CUP_NCG_BIN, (char*)G2S_GetBG2CharPtr() + CUP_BG_CHAR_OFFSET);
    file = load_file(ASSET_D_2D_MG_BG_CUP_NCL_BIN);
    GXS_LoadBGPltt(file, CUP_BG_PLTT_OFFSET, CUP_BG_PLTT_BYTES);
    deallocate(file);
    load_compressed_file_at(ASSET_D_2D_MG_BG_CUP2_2_NSC_BIN, G2S_GetBG0ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_CUP2_1_NSC_BIN, G2S_GetBG2ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_CUP_NCG_BIN, G2S_GetOBJCharPtr());
    file = load_file(ASSET_D_2D_MG_CUP_NCL_BIN);
    GXS_LoadOBJPltt(file, 0, CUP_OBJ_PLTT_BYTES);
    deallocate(file);

    g_frame_step = 1;
    mg_reset_record_banner_pos();
    s_mg_clear_banner_x = CUP_BANNER_X;
    s_mg_clear_banner_y = 0x88;
    s_mg_play_again_x = 0x40;
    s_mg_play_again_y = CUP_BUTTON_ROW_Y;
    s_mg_quit_x = 0xc0;
    s_mg_quit_y = CUP_BUTTON_ROW_Y;

    {
        int i;
        for (i = 0; i < CUP_NUM_CUPS; i++) {
            m_cup[i].x = s_cup_home_positions[i].x;
            m_cup[i].y = s_cup_home_positions[i].y;
            m_cup_scale[i] = FX32_CONST(1.0);
            m_cup_at_slot[i] = i;
            m_reveal_requested[i] = 1;
        }
    }

    start_round(MG_STATE_RETRY_PROMPT);
    cup_fx_clear_all(m_fx);
    return 1;
}

inline dScMgCup_c::dScMgCup_c()
{ }

void* d_sc_mg_cup_c_class_init()
{
    return new dScMgCup_c;
}

CupShuffleFx::CupShuffleFx()
{ }

PMF s_cup_state_table[8] = {
    &dScMgCup_c::state_setup,   &dScMgCup_c::state_prepare_shuffle,
    &dScMgCup_c::state_shuffle, &dScMgCup_c::state_wait_for_input,
    &dScMgCup_c::state_select,  &dScMgCup_c::run_result,
    &dScMgCup_c::state_finish,  &dScMgCup_c::run_idle,
};

extern "C" {
OamEntry s_cup_frame_sprite0[2] = {
    { 0x00c6, 0xc1d9, 0x0500, 0x0000 },
    { 0x00e9, 0x8000, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite1[2] = {
    { 0x00dc, 0xc1d4, 0x0400, 0x0000 },
    { 0x00fe, 0x81f7, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite2[2] = {
    { 0x00cc, 0xc1d1, 0x0410, 0x0000 },
    { 0x00ef, 0x81fe, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite3[4] = {
    { 0x4002, 0x41dd, 0x35dc, 0x0000 },
    { 0x40f2, 0x81df, 0x359c, 0x0000 },
    { 0x00cc, 0xc1d1, 0x0410, 0x0000 },
    { 0x00ef, 0x81fe, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite4[4] = {
    { 0x00f0, 0x81e0, 0x3598, 0x0000 },
    { 0x00e6, 0x41e8, 0x3536, 0x0000 },
    { 0x00c6, 0xc1d9, 0x0500, 0x0000 },
    { 0x00e9, 0x8000, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite5[5] = {
    { 0x00d4, 0x81e3, 0x0510, 0x0000 }, { 0x80d4, 0x8003, 0x0514, 0x0000 },
    { 0x40f4, 0x81e3, 0x0590, 0x0000 }, { 0x00f4, 0x4003, 0x0594, 0x0000 },
    { 0x00ea, 0x8000, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite6[8] = {
    { 0x00e8, 0x41e5, 0x35b6, 0x0000 }, { 0x40f8, 0x41dd, 0x35fc, 0x0000 },
    { 0x4000, 0x81e1, 0x35d8, 0x0000 }, { 0x00d4, 0x81e3, 0x0510, 0x0000 },
    { 0x80d4, 0x8003, 0x0514, 0x0000 }, { 0x40f4, 0x81e3, 0x0590, 0x0000 },
    { 0x00f4, 0x4003, 0x0594, 0x0000 }, { 0x00ea, 0x8000, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite7[9] = {
    { 0x00fb, 0x41e5, 0x35d0, 0x0000 }, { 0x00e4, 0x81de, 0x3488, 0x0000 },
    { 0x00d4, 0x81e3, 0x0510, 0x0000 }, { 0x80d4, 0x8003, 0x0514, 0x0000 },
    { 0x40f4, 0x81e3, 0x0590, 0x0000 }, { 0x00f4, 0x4003, 0x0594, 0x0000 },
    { 0x00ea, 0x8000, 0x251c, 0x0000 }, { 0x40fc, 0x41e7, 0x2518, 0x0000 },
    { 0x4004, 0x41e3, 0x24fc, 0xffff },
};
OamEntry s_cup_frame_sprite8[9] = {
    { 0x40f5, 0x81dd, 0x3558, 0x0000 }, { 0x00dc, 0x81dd, 0x3488, 0x0000 },
    { 0x00d4, 0x81e3, 0x0510, 0x0000 }, { 0x80d4, 0x8003, 0x0514, 0x0000 },
    { 0x40f4, 0x81e3, 0x0590, 0x0000 }, { 0x00f4, 0x4003, 0x0594, 0x0000 },
    { 0x00ea, 0x8000, 0x251c, 0x0000 }, { 0x40f9, 0x41e9, 0x2518, 0x0000 },
    { 0x4001, 0x41e5, 0x24fc, 0xffff },
};
OamEntry s_cup_frame_sprite9[9] = {
    { 0x40ef, 0x81de, 0x348c, 0x0000 }, { 0x00d7, 0x81dd, 0x3488, 0x0000 },
    { 0x00d4, 0x81e3, 0x0510, 0x0000 }, { 0x80d4, 0x8003, 0x0514, 0x0000 },
    { 0x40f4, 0x81e3, 0x0590, 0x0000 }, { 0x00f4, 0x4003, 0x0594, 0x0000 },
    { 0x00ea, 0x8000, 0x251c, 0x0000 }, { 0x40f9, 0x41e8, 0x2518, 0x0000 },
    { 0x4001, 0x41e2, 0x2538, 0xffff },
};
OamEntry s_cup_frame_sprite10[9] = {
    { 0x40ed, 0x81dc, 0x34cc, 0x0000 }, { 0x00d3, 0x81dd, 0x3488, 0x0000 },
    { 0x00d4, 0x81e3, 0x0510, 0x0000 }, { 0x80d4, 0x8003, 0x0514, 0x0000 },
    { 0x40f4, 0x81e3, 0x0590, 0x0000 }, { 0x00f4, 0x4003, 0x0594, 0x0000 },
    { 0x00ea, 0x8000, 0x251c, 0x0000 }, { 0x40f9, 0x41e6, 0x2518, 0x0000 },
    { 0x4001, 0x41e0, 0x2538, 0xffff },
};
OamEntry s_cup_frame_sprite11[10] = {
    { 0x00cc, 0x81df, 0x0508, 0x0000 }, { 0x80cc, 0x81ff, 0x050c, 0x0000 },
    { 0x80cc, 0x400f, 0x050e, 0x0000 }, { 0x40ec, 0x81df, 0x0588, 0x0000 },
    { 0x00ec, 0x41ff, 0x058c, 0x0000 }, { 0x80ec, 0x000f, 0x058e, 0x0000 },
    { 0x40fc, 0x41df, 0x05c8, 0x0000 }, { 0x40fc, 0x01ff, 0x05cc, 0x0000 },
    { 0x00fc, 0x000f, 0x05ce, 0x0000 }, { 0x00ea, 0x8001, 0x251c, 0xffff },
};
OamEntry s_cup_frame_sprite12[12] = {
    { 0x00f0, 0x81e0, 0x3598, 0x0000 }, { 0x00e6, 0x41e6, 0x3576, 0x0000 },
    { 0x00cc, 0x81df, 0x0508, 0x0000 }, { 0x80cc, 0x81ff, 0x050c, 0x0000 },
    { 0x80cc, 0x400f, 0x050e, 0x0000 }, { 0x40ec, 0x81df, 0x0588, 0x0000 },
    { 0x00ec, 0x41ff, 0x058c, 0x0000 }, { 0x80ec, 0x000f, 0x058e, 0x0000 },
    { 0x40fc, 0x41df, 0x05c8, 0x0000 }, { 0x40fc, 0x01ff, 0x05cc, 0x0000 },
    { 0x00fc, 0x000f, 0x05ce, 0x0000 }, { 0x00ea, 0x8001, 0x251c, 0xffff },
};
AnimStep s_cup_anim0[] = { { s_cup_frame_sprite5, 0 } };
AnimStep s_cup_anim1[] = {
    { s_cup_frame_sprite5, 1 }, { s_cup_frame_sprite11, 3 }, { s_cup_frame_sprite0, 3 },
    { s_cup_frame_sprite2, 3 }, { s_cup_frame_sprite1, 0 },
};
AnimStep s_cup_anim2[] = {
    { s_cup_frame_sprite1, 1 },  { s_cup_frame_sprite2, 3 }, { s_cup_frame_sprite0, 3 },
    { s_cup_frame_sprite11, 3 }, { s_cup_frame_sprite5, 0 },
};
AnimStep s_cup_anim3[] = { { s_cup_frame_sprite6, 0 } };
AnimStep s_cup_anim4[] = {
    { s_cup_frame_sprite6, 1 }, { s_cup_frame_sprite12, 3 }, { s_cup_frame_sprite4, 3 },
    { s_cup_frame_sprite3, 3 }, { s_cup_frame_sprite1, 0 },
};
AnimStep s_cup_anim5[] = {
    { s_cup_frame_sprite1, 1 },
    { s_cup_frame_sprite3, 3 },
};
AnimStep s_cup_anim6[] = {
    { s_cup_frame_sprite1, 1 },  { s_cup_frame_sprite3, 3 },  { s_cup_frame_sprite4, 3 },
    { s_cup_frame_sprite12, 3 }, { s_cup_frame_sprite7, 45 }, { s_cup_frame_sprite8, 3 },
    { s_cup_frame_sprite9, 3 },  { s_cup_frame_sprite10, 3 }, { s_cup_frame_sprite9, 3 },
    { s_cup_frame_sprite8, 3 },  { s_cup_frame_sprite7, 7 },  { s_cup_frame_sprite8, 3 },
    { s_cup_frame_sprite9, 3 },  { s_cup_frame_sprite10, 3 }, { s_cup_frame_sprite9, 3 },
    { s_cup_frame_sprite8, 3 },  { s_cup_frame_sprite7, 0 },
};
}

RoundRow s_cup_round_table[10] = {
    { 8, 1, 0 },  { 10, 4, 3 }, { 12, 7, 6 }, { 8, 1, 0 },  { 10, 2, 1 },
    { 12, 4, 3 }, { 14, 6, 5 }, { 10, 2, 1 }, { 12, 4, 3 }, { 16, 7, 6 },
};

RestPos s_cup_home_positions[3] = {
    { 60 << 12, 112 << 12 },
    { 140 << 12, 112 << 12 },
    { 220 << 12, 112 << 12 },
};

IdxPair s_cup_swap_first[3] = { { 0, 1 }, { 1, 2 }, { 0, 2 } };

AnimStep* s_cup_anim_table[7] = {
    s_cup_anim0, s_cup_anim1, s_cup_anim2, s_cup_anim3, s_cup_anim4, s_cup_anim5, s_cup_anim6,
};

OamEntry s_cup_fx_template0 = { 0x00f8, 0x41f8, 0x15d2, 0xffff };
OamEntry s_cup_fx_template1 = { 0x00f8, 0x41f8, 0x15d4, 0xffff };
OamEntry s_cup_fx_template2 = { 0x00fc, 0x01fc, 0x15f6, 0xffff };
OamEntry s_cup_fx_template3 = { 0x00fc, 0x01fc, 0x15f7, 0xffff };
OamEntry* s_cup_fx_sprites[4]
        = { &s_cup_fx_template0, &s_cup_fx_template1, &s_cup_fx_template2, &s_cup_fx_template3 };
u8 s_cup_fx_frame_sprites[14] = { 3, 2, 1, 0, 1, 2, 0, 0, 0, 0, 0, 0, 1, 2 };
CupShuffleOffset s_cup_shuffle_offsets[CUP_NUM_SHUFFLE_OFFSETS]
        = { { -40, 16 }, { 0, 24 }, { 15, 9 }, { -30, 18 }, { 5, 19 }, { -20, 20 }, { 10, 14 }, { -10, 22 } };
s16 s_cup_shuffle_speeds[16] = { 512,  -512,  1024, -1024, 1536, -1536, 2048, -2048,
                                 2560, -2560, 3072, -3072, 3584, -3584, 4096, -4096 };
int s_cup_fx_scales[14]
        = { 6144, 4096, 4096, 3584, 4096, 4096, 4096, 2048, 2048, 2560, 3072, 3584, 4096, 4096 };
extern "C" {
BaseSpawnInfo<void> g_profile_mg_cup = { d_sc_mg_cup_c_class_init, 361, 361 };
}
