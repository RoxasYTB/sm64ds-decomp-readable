enum DSMgBscAssetId {
    ASSET_D_2D_MG_BIG_SMALL_NCL_BIN = 0x00b3
};

#include "minigame/lucky_stars.h"

#define BSC_NUM_CARDS         2
#define BSC_NUM_VALUES        5
#define BSC_FLIP_FRAMES       3
#define BSC_REVEAL_TICKS      4
#define BSC_REVEAL_FRAMES     4
#define BSC_OBJ_PLTT_BYTES    0x100
#define BSC_TOP_SCREEN_Y_OFFSET 0x20
#define BSC_CREDITS_X         0xc
#define BSC_CREDITS_Y         0xc
#define BSC_TALLY_X           0xe0
#define BSC_TALLY_Y           0x14
#define BSC_SCORE_PER_TIER    5
#define BSC_MAX_TIER          3
#define BSC_APPROACH_RATE     0x800
#define BSC_APPROACH_MIN_STEP 0x200
#define BSC_CARD_Y            FX32_CONST(96)
#define BSC_CARD_OFF_X        FX32_CONST(64)
#define BSC_TOUCH_HALF_W      0x10
#define BSC_TOUCH_HALF_H      0x18
#define BSC_HALF_SECOND_FRAMES 30
#include "nitro/hw/io_registers.h"
#include "minigame/picture_poker.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "game/actor/spawn_params.h"
#include "engine/render/sprite_attributes.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"

int s_bsc_big_small_ncg_by_language[5] = { 178, 180, 175, 176, 177 };

int s_bsc_lane_x[2] = { 0x58000, 0xa8000 };

OamEntry s_bsc_card_sprite0[2] = { { 0x00e8, 0x81f0, 0x0000, 0x0000 }, { 0x4008, 0x81f0, 0x0080, 0xffff } };
OamEntry s_bsc_card_sprite2[2] = { { 0x80e8, 0x41fc, 0x101e, 0x0000 }, { 0x8008, 0x01fc, 0x109e, 0xffff } };
OamEntry s_bsc_card_sprite3[2] = { { 0x80e8, 0x81f8, 0x100a, 0x0000 }, { 0x0008, 0x41f8, 0x108a, 0xffff } };
OamEntry s_bsc_card_sprite4[2] = { { 0x00e8, 0x81f0, 0x1006, 0x0000 }, { 0x4008, 0x81f0, 0x1086, 0xffff } };
OamEntry s_bsc_card_sprite6[2] = { { 0x00e8, 0x81f0, 0x100c, 0x0000 }, { 0x4008, 0x81f0, 0x108c, 0xffff } };
OamEntry s_bsc_card_sprite7[2] = { { 0x80e8, 0x81f8, 0x1016, 0x0000 }, { 0x0008, 0x41f8, 0x1096, 0xffff } };
OamEntry s_bsc_card_sprite8[2] = { { 0x00e8, 0x81f0, 0x1012, 0x0000 }, { 0x4008, 0x81f0, 0x1092, 0xffff } };
OamEntry s_bsc_card_sprite9[2] = { { 0x80e8, 0x81f8, 0x101c, 0x0000 }, { 0x0008, 0x41f8, 0x109c, 0xffff } };
OamEntry s_bsc_card_sprite10[2] = { { 0x00e8, 0x81f0, 0x1018, 0x0000 }, { 0x4008, 0x81f0, 0x1098, 0xffff } };
OamEntry s_bsc_card_sprite11[2] = { { 0x80e8, 0x81f8, 0x10c4, 0x0000 }, { 0x0008, 0x41f8, 0x1144, 0xffff } };
OamEntry s_bsc_card_sprite5[2] = { { 0x80e8, 0x81f8, 0x1010, 0x0000 }, { 0x0008, 0x41f8, 0x1090, 0xffff } };
OamEntry s_bsc_card_sprite12[2] = { { 0x00e8, 0x81f0, 0x10c0, 0x0000 }, { 0x4008, 0x81f0, 0x1140, 0xffff } };
OamEntry s_bsc_card_sprite1[2] = { { 0x80e8, 0x81f8, 0x0004, 0x0000 }, { 0x0008, 0x41f8, 0x0084, 0xffff } };

OamEntry* s_bsc_card_sprites[13] = {
    s_bsc_card_sprite0,  s_bsc_card_sprite1,  s_bsc_card_sprite2,  s_bsc_card_sprite3, s_bsc_card_sprite4,
    s_bsc_card_sprite5,  s_bsc_card_sprite6,  s_bsc_card_sprite7,  s_bsc_card_sprite8, s_bsc_card_sprite9,
    s_bsc_card_sprite10, s_bsc_card_sprite11, s_bsc_card_sprite12,
};

typedef void (dScMgBSC_c::*state_handler)();
extern state_handler s_bsc_state_table[];

extern "C" {
extern short g_mg_coins_status;
extern int approach_asymptotic_min_step(int* ptr, int target, int rate, int limit, int step);
extern void mg_resume_shared_state(void);
extern int g_mg_coins_in_play;
extern void mg_submit_score(int self);
extern void mg_set_shared_state(int v);
extern void mg_save_record_pair(int a, int b);
extern int s_mg_coins_bet_placed;
extern void free_gfx_slots_by_id(int arg);
void hud_render_sprite(OamEntry* sprite, int x, int y, int a3, int a4);
extern unsigned char g_main_screen_layers;
extern int g_frame_step;
extern s32 get_game_language(void);
extern u32 load_compressed_file_at(int fileID, void* target);
extern void* load_file(int handle);
}
extern void mg_coins_start_payout(int x);
extern void mg_coins_start_lose(void);
extern void mg_coins_reset(void);
void mg_coins_update(void);
extern void load_card2_sub_bg3(void*);

namespace Audio {
void play_bank2_2_d(u32 id);
}

void* d_sc_mg_bsc_c_class_init()
{
    return new dScMgBSC_c;
}

BaseSpawnInfo<void> g_profile_mg_bs_card = { d_sc_mg_bsc_c_class_init, 0x184, 0x184 };

s32 dScMgBSC_c::init_resources()
{
    void* palette_data;
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    load_card2_sub_bg3(this);
    load_compressed_file_at(s_bsc_big_small_ncg_by_language[get_game_language()], G2S_GetOBJCharPtr());
    palette_data = load_file(ASSET_D_2D_MG_BIG_SMALL_NCL_BIN);
    GXS_LoadOBJPltt(palette_data, 0, BSC_OBJ_PLTT_BYTES);
    deallocate(palette_data);
    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;
    mg_set_top_screen_y_offset(BSC_TOP_SCREEN_Y_OFFSET);
    mg_place_banners_on_top_screen();
    g_frame_step = 1;
    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
    this->start_round(MG_STATE_RETRY_PROMPT);
    return 1;
}

s32 dScMgBSC_c::behavior()
{
    (this->*s_bsc_state_table[m_state])();
    mg_coins_update();
    m_dealer.refresh_frame();
    return 1;
}

s32 dScMgBSC_c::render()
{
    int card_index;

    camera_init_dealer_view(&m_camera);
    if (m_state >= STATE_WAIT_DEAL) {
        for (card_index = 0; card_index < BSC_NUM_CARDS; card_index++) {
            if (m_card_frame[card_index] < BSC_FLIP_FRAMES) {
                hud_render_sprite(
                        s_bsc_card_sprites[m_card_frame[card_index]],
                        m_card_pos[card_index].x >> 12,
                        m_card_pos[card_index].y >> 12,
                        -1,
                        -1
                );
            } else {
                hud_render_sprite(
                        s_bsc_card_sprites[m_card_frame[card_index] + m_card_value[card_index] * 2],
                        m_card_pos[card_index].x >> 12,
                        m_card_pos[card_index].y >> 12,
                        -1,
                        -1
                );
            }
        }
    }
    mg_coins_draw();
    draw_credits(BSC_CREDITS_X, BSC_CREDITS_Y, 0);
    draw_score_tally(BSC_TALLY_X, BSC_TALLY_Y, 1);
    m_dealer.draw_self();
    return 1;
}

void dScMgBSC_c::start_round(int mode)
{
    if (mode != MG_STATE_WIN && mode != MG_STATE_LOSE && mode == MG_STATE_RETRY_PROMPT) {
        m_hud_score = mg_get_saved_record1();
        mg_submit_score(m_hud_score);
    }
    mg_coins_reset();
    g_mg_coins_show_delta = 1;
    m_state = STATE_DEAL_CARDS;
}

s32 dScMgBSC_c::can_end_state(int mode)
{
    int state;
    if (m_state == STATE_WAIT_RESULT) {
        if (m_dealer.is_idle() != 0) {
            if (mode == MG_STATE_WIN) {
                free_gfx_slots_by_id(MG_BANNER_NONE);
                m_state = STATE_WAIT_WIN;
            } else if (mode == MG_STATE_LOSE) {
                free_gfx_slots_by_id(MG_BANNER_NONE);
                m_state = STATE_WAIT_LOSE;
            }
        } else {
            return 0;
        }
    }
    state = m_state;
    if (state < STATE_WAIT_COINS || g_mg_coins_status != 1)
        return 0;
    if (state == STATE_WAIT_COINS && g_mg_coins_status == 1)
        mg_save_record_pair(m_credits, m_hud_score);
    return 1;
}

void dScMgBSC_c::on_deal_done()
{
    int score = m_hud_score;
    u32 tier = score / BSC_SCORE_PER_TIER;
    if (tier > BSC_MAX_TIER) {
        tier = BSC_MAX_TIER;
    }
    mg_coins_raise_bet(tier + 1);
}

void dScMgBSC_c::state_deal_cards()
{
    unsigned char value_used[BSC_NUM_VALUES];
    int value_index;
    int card_index;
    unsigned char card_value;

    for (value_index = 0; value_index < BSC_NUM_VALUES; value_index++)
        value_used[value_index] = 0;

    for (card_index = 0; card_index < BSC_NUM_CARDS; card_index++) {
        m_card_pos[card_index].x = FX32_CONST(128);
        m_card_pos[card_index].y = -FX32_CONST(64);
        card_value = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) % BSC_NUM_VALUES;
        for (;;) {
            if (value_used[card_value] == 0) {
                m_card_value[card_index] = card_value;
                value_used[card_value] = 1;
                break;
            }
            card_value++;
            card_value %= BSC_NUM_VALUES;
        }
        m_card_frame[card_index] = 0;
    }

    m_other_card = 0;
    m_chosen_card = 1;
    m_cards_dealt = 0;
    m_dealer.start_shuffle(3, BSC_NUM_CARDS, &m_cards_dealt);

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }

    m_state += 1;
}

void dScMgBSC_c::state_wait_deal()
{
    int card_index;
    int cards_arrived;
    int x_reached;

    cards_arrived = 0;
    for (card_index = 0; card_index < m_cards_dealt; card_index++) {
        if (approach_asymptotic_min_step(
                    &m_card_pos[card_index].x,
                    s_bsc_lane_x[card_index],
                    BSC_APPROACH_RATE,
                    FX32_CONST(16),
                    BSC_APPROACH_MIN_STEP
            )
            == 0)
            x_reached = 1;
        else
            x_reached = 0;

        if (approach_asymptotic_min_step(
                    &m_card_pos[card_index].y,
                    BSC_CARD_Y,
                    BSC_APPROACH_RATE,
                    FX32_CONST(16),
                    BSC_APPROACH_MIN_STEP
            )
            == 0) {
            if (x_reached != 0)
                cards_arrived++;
        }
    }

    if (cards_arrived < BSC_NUM_CARDS)
        return;
    m_state++;
}

void dScMgBSC_c::state_choose_card()
{
    unsigned int player_slot = g_active_player_slot;
    int touch_pressed = 0;
    int lane;
    if (g_touch_info[player_slot].held != 0) {
        if (g_touch_info[player_slot].edge != 0)
            touch_pressed = 1;
    }
    if (touch_pressed == 0)
        return;
    for (lane = 0; lane < BSC_NUM_CARDS; lane++) {
        int dx = g_touch_info[g_active_player_slot].x - (s_bsc_lane_x[lane] >> 12);
        int dy = g_touch_info[g_active_player_slot].y - (BSC_CARD_Y >> 12);
        if (dx < -BSC_TOUCH_HALF_W)
            continue;
        if (dx > BSC_TOUCH_HALF_W)
            continue;
        if (dy < -BSC_TOUCH_HALF_H)
            continue;
        if (dy > BSC_TOUCH_HALF_H)
            continue;
        m_chosen_card = lane;
        m_other_card = lane ^ 1;
        m_reveal_tick = 0;
        m_state += 1;
        s_mg_coins_bet_placed = 1;
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TOUCH);
    }
}

void dScMgBSC_c::state_move_cards()
{
    int chosen_arrived = approach_linear(m_card_pos[m_chosen_card].y, FX32_CONST(144), FX32_CONST(4)) & 1;
    int other_arrived = approach_linear(m_card_pos[m_other_card].y, FX32_CONST(48), FX32_CONST(4)) & 1;

    if (chosen_arrived == 0)
        return;
    if (other_arrived == 0)
        return;

    m_state_timer = BSC_HALF_SECOND_FRAMES;
    m_state += 1;
}

void dScMgBSC_c::state_wait_move()
{
    m_state_timer = m_state_timer - 1;
    if (m_state_timer > 0)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_LS);
    m_state = m_state + 1;
}

void dScMgBSC_c::state_reveal_cards()
{
    int card_index;
    m_reveal_tick += 1;
    if (m_reveal_tick < BSC_REVEAL_TICKS)
        return;
    m_reveal_tick = 0;
    for (card_index = 0; card_index < BSC_NUM_CARDS; card_index++)
        m_card_frame[card_index] += 1;
    if (m_card_frame[m_other_card] < BSC_REVEAL_FRAMES)
        return;
    m_state_timer = BSC_HALF_SECOND_FRAMES;
    m_state += 1;
    m_prompt_enabled = 0;
    {
        u8 chosen_value = m_card_value[m_chosen_card];
        u8 other_value = m_card_value[m_other_card];
        int credits = m_credits;
        int score = m_hud_score;
        if (chosen_value > other_value) {
            credits += g_mg_coins_in_play * 2;
            score = score + 1;
        } else {
            score = score - 1;
        }
        mg_save_record_pair(credits, score);
    }
}

void dScMgBSC_c::state_judge_cards()
{
    int* score;

    m_state_timer = m_state_timer - 1;
    if (m_state_timer > 0)
        return;

    if (m_card_value[m_chosen_card] > m_card_value[m_other_card]) {
        if (m_hud_score < MG_COUNTER_MAX) {
            score = &m_hud_score;
            *score = *score + 1;
        }
        if (m_hud_score > m_best_hud_score)
            m_best_hud_score = m_hud_score;
        mg_submit_score(m_hud_score);
        mg_set_shared_state(MG_STATE_WIN);
        m_dealer.play_win();
        m_state = STATE_WAIT_RESULT;
    } else {
        if (m_hud_score > 0) {
            score = &m_hud_score;
            *score = *score - 1;
        }
        mg_set_shared_state(MG_STATE_LOSE);
        m_dealer.play_lose();
        m_state = STATE_WAIT_RESULT;
    }
}

void dScMgBSC_c::state_table_reaction()
{
    if (m_state == STATE_WIN_REACTION) {
        m_dealer.play_win();
        m_state = STATE_WAIT_WIN;
    } else {
        m_dealer.play_lose();
        m_state = STATE_WAIT_LOSE;
    }
}

void dScMgBSC_c::state_wait_table()
{
    if (m_dealer.is_idle() == 0)
        return;
    if (m_state == STATE_WAIT_WIN) {
        mg_coins_start_payout(g_mg_coins_in_play << 1);
        m_state = STATE_WAIT_COINS;
    } else {
        mg_coins_start_lose();
        m_state = STATE_RETURN_CARDS;
    }
}

void dScMgBSC_c::state_return_cards()
{
    int cards_returned;
    int card_index;
    FxVec2* card_pos;

    if (g_mg_coins_status != 1) {
        return;
    }
    if (m_credits <= 0) {
        cards_returned = 0;
        card_index = 0;
        if (m_cards_dealt > 0) {
            card_pos = &m_card_pos[0];
            do {
                if (approach_asymptotic_min_step(
                            (int*)card_pos,
                            -BSC_CARD_OFF_X,
                            BSC_APPROACH_RATE,
                            FX32_CONST(12),
                            BSC_APPROACH_MIN_STEP
                    )
                    == 0) {
                    cards_returned++;
                }
                card_index++;
                card_pos++;
            } while (card_index < m_cards_dealt);
        }
        if (cards_returned < BSC_NUM_CARDS) {
            return;
        }
    }
    mg_resume_shared_state();
    m_state = STATE_WAIT_COINS;
}

void dScMgBSC_c::state_done()
{ }

state_handler s_bsc_state_table[14] = {
    &dScMgBSC_c::state_deal_cards,  &dScMgBSC_c::state_wait_deal,      &dScMgBSC_c::state_choose_card,
    &dScMgBSC_c::state_move_cards,  &dScMgBSC_c::state_wait_move,      &dScMgBSC_c::state_reveal_cards,
    &dScMgBSC_c::state_judge_cards, &dScMgBSC_c::state_table_reaction, &dScMgBSC_c::state_table_reaction,
    &dScMgBSC_c::state_wait_table,  &dScMgBSC_c::state_wait_table,     &dScMgBSC_c::state_return_cards,
    &dScMgBSC_c::state_done,        &dScMgBSC_c::state_done,
};
