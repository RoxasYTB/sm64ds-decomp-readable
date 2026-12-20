enum DScMgMemory2CAssetId {
    ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb
};

#define MEMORY2_PLAYER_REST_X     12
#define MEMORY2_PLAYER_REST_STEP  16
#define MEMORY2_PLAYER_REST_Y     44
#define MEMORY2_ARRIVE_RADIUS     3
#define MEMORY2_CARD_ARRIVE_RADIUS 6
#define MEMORY2_CARD_TOUCH_HALF_W 0x10
#define MEMORY2_CARD_TOUCH_HALF_H 0x16
#define MEMORY2_MAX_MISSES        5
#define MEMORY2_COINS_PER_LIFE    5
#define MEMORY2_FLIP_ALL_FRAMES   32
#define MEMORY2_NO_CARD           0xff
#define MEMORY2_NUM_PREVIEW_CARDS 8
#define MEMORY2_MESSAGE_X         0xe0
#define MEMORY2_MESSAGE_Y         0x14
#define MEMORY2_CURSOR_X          0xe0
#define MEMORY2_CURSOR_Y          0xa0
#define MEMORY2_CREDITS_X         0xc
#define MEMORY2_CREDITS_Y         0xc
#define MEMORY2_CURSOR_BLINK_FRAMES 20
#define MEMORY2_RESULT_WAIT_FRAMES  64
#define MEMORY2_CARD_DELAY_FRAMES   16
#define MEMORY2_DIFFICULTY_EASY       0
#define MEMORY2_DIFFICULTY_HARD       2
#define MEMORY2_FLIP_TIME_MASK        0xff
#define MEMORY2_PAIR_SIZE         2
#define MEMORY2_FLIP_FRAMES       5
#define MEMORY2_LAST_FLIP_FRAME   4
#define MEMORY2_CARD_W            0x18
#define MEMORY2_FLY_CATCHUP_PX    4
#define MEMORY2_PREVIEW_STEP_FRAMES 20
#define MEMORY2_PREVIEW_BASE_FRAMES 80
#define MEMORY2_DEAL_SIGNALS_NORMAL 2
#define MEMORY2_DEAL_SIGNALS_HARD   3
#define MEMORY2_DEAL_SIGNALS_FOURTH 4
#define MEMORY2_SHUFFLE_ROUNDS    4
#define MEMORY2_PAIRS_EASY        8
#define MEMORY2_PAIRS_MEDIUM      9
#define MEMORY2_PAIRS_HARD        10
#define MEMORY2_MEDIUM_SCORE      5
#define MEMORY2_HARD_SCORE        10
#define MEMORY2_NUM_PLAYERS       3
#define MEMORY2_OBJ_PLTT_BYTES    0x100
#define MEMORY2_TOP_SCREEN_Y_OFFSET 0x20

#include "minigame/memory_master.h"
#include "nitro/hw/io_registers.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "game/player/player_controls.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"

#define MEMORY2_SETUP  0
#define MEMORY2_PLAY   1
#define MEMORY2_JUDGE  2
#define MEMORY2_RESULT 3
#define MEMORY2_EXIT   4

namespace CoreLib {
s16 atan2(s32, s32);
}

typedef void (dScMgMemory2_c::*d_sc_mg_memory2_c_state)();
typedef void (dScMgMemory2_c::*d_sc_mg_memory2_c_card_state)(int);
extern "C" d_sc_mg_memory2_c_card_state s_memory2_card_table[];

extern "C" d_sc_mg_memory2_c_state s_memory2_result_table[];
extern "C" d_sc_mg_memory2_c_state s_memory2_state_table[];
extern "C" d_sc_mg_memory2_c_state s_memory2_round_table[];

extern "C" {
extern void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);

u16 s_memory2_card_positions_difficulty2[40] = {
    0x0040, 0x00a8, 0x0060, 0x00a8, 0x0080, 0x00a8, 0x00a0, 0x00a8, 0x00c0, 0x00a8,
    0x0040, 0x0078, 0x0060, 0x0078, 0x0080, 0x0078, 0x00a0, 0x0078, 0x00c0, 0x0078,
    0x0040, 0x0048, 0x0060, 0x0048, 0x0080, 0x0048, 0x00a0, 0x0048, 0x00c0, 0x0048,
    0x0040, 0x0018, 0x0060, 0x0018, 0x0080, 0x0018, 0x00a0, 0x0018, 0x00c0, 0x0018,
};

u16 s_memory2_card_frame_sprites[56] = {
    0,  0,  0, 0, 0, 0,  1,  2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2, 8, 7, 0,  1,  2, 10, 9, 0,  1,  2,
    12, 11, 0, 1, 2, 14, 13, 0, 1, 2, 16, 15, 0, 1, 2, 18, 17, 0, 1, 2, 20, 19, 0, 1,  2, 22, 21, 0,
};
extern OamEntry* s_memory2_card_sprites[];
extern const s32 s_memory2_fly_away_limit_per_mode[3] = {
    4,
    6,
    5,
};
extern u16 s_memory2_card_positions_difficulty0[];
extern u16 s_memory2_card_positions_difficulty1[];
u16* s_memory2_card_positions_per_difficulty[] = { s_memory2_card_positions_difficulty0,
                                                   s_memory2_card_positions_difficulty1,
                                                   s_memory2_card_positions_difficulty2 };
unsigned short s_memory2_flip_frame_times[6] = { 8, 6, 4, 6, 24, 24 };
extern void mg_save_record_pair(int first, int second);
extern const int s_memory2_result_rows_per_difficulty[3] = {
    4,
    3,
    4,
};
extern const int s_memory2_result_cols_per_difficulty[3] = {
    4,
    6,
    5,
};
extern short g_mg_coins_status;
extern void mg_set_shared_state(int);
extern void mg_submit_score(int self);
extern const int s_memory2_fourth_deals_per_difficulty[3] = {
    16,
    18,
    20,
};
extern const int s_memory2_hard_deals_per_mode[3] = {
    12,
    18,
    15,
};
extern const int s_memory2_normal_deals_per_difficulty[3] = {
    8,
    12,
    10,
};
extern const int s_memory2_easy_deals_per_difficulty[3] = {
    4,
    6,
    5,
};
extern const int s_memory2_preview_count_per_difficulty[3] = {
    4,
    6,
    8,
};
extern const int s_memory2_preview_time_per_difficulty[3] = {
    16,
    18,
    20,
};
extern void free_gfx_slots_by_id(int arg);
s32 get_game_language(void);
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
void deallocate(void* ptr);
int mg_get_saved_record0(void);
int mg_get_saved_record1(void);
void mg_set_top_screen_y_offset(int v);
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}
extern void mg_coins_start_lose_one_more(void);
extern void mg_coins_start_payout(int count);
extern void mg_set_perfect_banner(void);
extern void mg_coins_reset(void);
extern void mg_coins_update(void);
void load_card2_sub_bg3(void*);
void mg_place_banners_on_top_screen(void);

#define MEMORY2(p) ((dScMgMemory2_c *)(p))

#pragma defer_codegen off

dScMgMemory2_c::~dScMgMemory2_c()
{ }

void dScMgMemory2_c::draw_message()
{
    if (m_message_visible == 0)
        return;
    draw_score_tally(MEMORY2_MESSAGE_X, MEMORY2_MESSAGE_Y, 1);
}

void dScMgMemory2_c::draw_cursor()
{
    if (m_cursor.enabled == 0)
        return;
    draw_blink_sprite(MEMORY2_CURSOR_X, MEMORY2_CURSOR_Y);
}

void dScMgMemory2_c::update_cursor()
{
    if (m_cursor.visible == 0)
        return;
    {
        unsigned short* timer = &m_cursor.blink_timer;
        *timer = *timer + 1;
        if (*timer < MEMORY2_CURSOR_BLINK_FRAMES)
            return;
        *timer = 0;
    }
    m_cursor.frame++;
    m_cursor.frame &= 1;
}

void dScMgMemory2_c::show_cursor()
{
    m_cursor.visible = 1;
    m_cursor.enabled = 1;
    m_cursor.x = FX32_CONST(236);
    m_cursor.y = FX32_CONST(168);
    m_cursor.blink_timer = 0;
    m_cursor.frame = 0;
}

void dScMgMemory2_c::hide_cursor()
{
    m_cursor.visible = 0;
    m_cursor.enabled = 0;
}

void dScMgMemory2_c::player_wait(int)
{ }

void dScMgMemory2_c::player_move(int player)
{
    int target_x = player * MEMORY2_PLAYER_REST_STEP + MEMORY2_PLAYER_REST_X;
    int dx, dy;

    dx = target_x - (m_players[player].x >> 12);
    dy = -MEMORY2_PLAYER_REST_Y - (m_players[player].y >> 12);

    m_players[player].angle = CoreLib::atan2(dy, dx);

    m_players[player].speed += FX32_CONST(0.125);

    {
        fx16 c = FX_CosIdx((u16)m_players[player].angle >> 4);
        m_players[player].x += FX_MUL(c, m_players[player].speed);
    }
    {
        fx16 s = FX_SinIdx((u16)m_players[player].angle >> 4);
        m_players[player].y += FX_MUL(s, m_players[player].speed);
    }

    dx = target_x - (m_players[player].x >> 12);
    dy = -MEMORY2_PLAYER_REST_Y - (m_players[player].y >> 12);

    if (dx < -MEMORY2_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY2_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY2_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY2_ARRIVE_RADIUS)
        return;

    m_players[player].x = target_x << 12;
    m_players[player].y = -FX32_CONST(44);
    m_players[player].state = PLAYER_WAIT;
}

void dScMgMemory2_c::player_drop(int player)
{
    if (m_players[player].delay != 0) {
        m_players[player].delay--;
        if ((s16)m_players[player].delay < 0)
            m_players[player].delay = 0;
        return;
    }
    m_players[player].x = FX32_CONST(12);
    m_players[player].y = FX32_CONST(12);
    m_players[player].dropped = 1;
    m_players[player].state = PLAYER_MOVE;
    m_players[player].speed = FX32_CONST(0.75);
}

void dScMgMemory2_c::init_players()
{
    int marker_count;
    int marker_index;

    if (g_mg_scene != 0)
        marker_count = g_mg_scene->m_credits;
    else
        marker_count = 0;
    if (marker_count >= MEMORY2_MAX_MISSES)
        marker_count = MEMORY2_MAX_MISSES;

    m_max_misses = marker_count;
    for (marker_index = 0; marker_index < marker_count; marker_index++) {
        m_players[marker_index].active = 1;
        m_players[marker_index].state = 0;
        m_players[marker_index].delay = marker_index * 16;
    }
}

void mg_save_record_pair(int r0arg, int r1arg);
inline int* word_at(char* p)
{
    return (int*)p;
}

void dScMgMemory2_c::check_finished()
{
    if (m_pairs_found >= m_target_pairs) {
        m_result_timer = MEMORY2_RESULT_WAIT_FRAMES;
        m_state = STATE_RESULT;
        m_substate = RESULT_WAIT;
        mg_save_record_pair(
                (MEMORY2_MAX_MISSES - m_misses) * MEMORY2_COINS_PER_LIFE + *word_at((char*)&m_credits),
                m_hud_score + 1
        );
    }
    if (m_misses >= m_max_misses) {
        m_result_timer = MEMORY2_RESULT_WAIT_FRAMES;
        m_state = STATE_RESULT;
        m_substate = RESULT_WAIT;
        mg_save_record_pair(m_credits, m_hud_score - 1);
    }
}

void dScMgMemory2_c::judge_pair()
{
    int first, second;
    unsigned char *first_state, *second_state;
    if (m_selected_count < MEMORY2_PAIR_SIZE)
        return;
    first = m_selected_cards[0];
    first_state = &m_cards[first].state;
    second = m_selected_cards[1];
    if (*first_state != CARD_WAIT)
        return;
    second_state = &m_cards[second].state;
    if (*second_state != CARD_WAIT)
        return;
    if (m_cards[first].value == m_cards[second].value) {
        m_cards[first].active = 0;
        m_cards[first].visible = 0;
        m_cards[second].active = 0;
        m_cards[second].visible = 0;
        sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
        Audio::play_bank2_2_d(NCS_SE_MGM_L_PAIR);
        m_pairs_found += 1;
        m_selected_count = 0;
    } else {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        Audio::play_bank2_2_d(NCS_SE_MGM_L_NOPAIR);
        m_misses += 1;
        mg_coins_start_lose_one_more();
        if (m_misses < m_max_misses) {
            *first_state = CARD_FLIP_DOWN;
            *second_state = CARD_FLIP_DOWN;
            m_selected_count = 0;
        }
    }
}

#pragma push
#pragma opt_propagation off
void dScMgMemory2_c::draw_cards()
{
    char* raw = (char*)this;
    int card_index;
    int sprite, dimmed;
    char* p;

    p = raw;
    card_index = 0;
    do {
        if (MEMORY2(p)->m_cards[0].visible != 0) {
            dimmed = 0;
            if (m_state != STATE_JUDGE_PAIRS)
                dimmed = 1;
            sprite = s_memory2_card_frame_sprites
                    [MEMORY2(p)->m_cards[0].value * MEMORY2_FLIP_FRAMES + MEMORY2(p)->m_cards[0].frame];
            hud_render_sprite(
                    s_memory2_card_sprites[sprite],
                    MEMORY2(p)->m_cards[0].x >> 12,
                    MEMORY2(p)->m_cards[0].y >> 12,
                    -1,
                    dimmed
            );
        }
        card_index += 1;
        p += sizeof(DMgMemory2CardC);
    } while (card_index < CARD_NUM);
}
#pragma pop

void dScMgMemory2_c::update_cards()
{
    int card_index;
    for (card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active)
            (this->*s_memory2_card_table[m_cards[card_index].state])(card_index);
    }
}

void dScMgMemory2_c::card_fly_away(int card_index)
{
    s32 row_width;
    s32 column;
    s32 preceding_offset;
    s32 scan_limit;

    m_cards[card_index].x -= FX32_CONST(16);
    if (m_cards[card_index].fly_away_started == 0) {
        row_width = s_memory2_fly_away_limit_per_mode[m_difficulty];
        column = card_index;
        if (card_index >= row_width) {
            scan_limit = row_width;
            do {
                column -= scan_limit;
            } while (column >= scan_limit);
        }
        if (column == 0) {
            m_cards[card_index].fly_away_started = 1;
            return;
        }
        scan_limit = column + 1;
        preceding_offset = 1;
        if (scan_limit > 1) {
            do {
                if (m_cards[card_index - preceding_offset].active != 0) {
                    if (((m_cards[card_index].x - m_cards[card_index - preceding_offset].x) >> 12)
                        <= MEMORY2_FLY_CATCHUP_PX) {
                        m_cards[card_index].fly_away_started = 1;
                        m_cards[card_index - preceding_offset].state = CARD_FLY_AWAY;
                    }
                }
                preceding_offset++;
            } while (preceding_offset < scan_limit);
        }
    }
    if ((m_cards[card_index].x >> 12) > -MEMORY2_CARD_W) {
        return;
    }
    m_cards[card_index].active = 0;
    m_cards[card_index].visible = 0;
}

void dScMgMemory2_c::card_flip_down(int card_index)
{
    unsigned short elapsed;
    m_cards[card_index].anim_timer += 1;
    elapsed = m_cards[card_index].anim_timer;
    if (elapsed < (s_memory2_flip_frame_times[m_cards[card_index].frame] & MEMORY2_FLIP_TIME_MASK))
        return;
    m_cards[card_index].anim_timer = 0;
    m_cards[card_index].frame -= 1;
    if (m_cards[card_index].frame == 0)
        m_cards[card_index].state = CARD_SELECT;
}

void dScMgMemory2_c::card_wait(int)
{ }

void dScMgMemory2_c::card_flip_up(int card_index)
{
    unsigned short* timer = &m_cards[card_index].anim_timer;
    unsigned char* frame = &m_cards[card_index].frame;
    *timer = *timer + 1;
    if (*timer < (s_memory2_flip_frame_times[*frame] & MEMORY2_FLIP_TIME_MASK))
        return;
    *timer = 0;
    *frame = *frame + 1;
    if (*frame > MEMORY2_LAST_FLIP_FRAME) {
        *frame = MEMORY2_LAST_FLIP_FRAME;
        m_cards[card_index].state = CARD_WAIT;
    }
}

void dScMgMemory2_c::card_select(int card_index)
{
    unsigned int selection_index;
    unsigned int player_slot;
    int touch_pressed;
    int dx, dy;

    selection_index = m_selected_count;
    if (selection_index >= MEMORY2_PAIR_SIZE)
        return;

    player_slot = g_active_player_slot;
    touch_pressed = 0;
    if (g_touch_info[player_slot].held != 0) {
        if (g_touch_info[player_slot].edge != 0) {
            touch_pressed = 1;
        }
    }
    if (touch_pressed == 0)
        return;

    dx = g_touch_info[g_active_player_slot].x - (m_cards[card_index].x >> 12);
    dy = g_touch_info[g_active_player_slot].y - (m_cards[card_index].y >> 12);

    if (dx < -MEMORY2_CARD_TOUCH_HALF_W)
        return;
    if (dx > MEMORY2_CARD_TOUCH_HALF_W)
        return;
    if (dy < -MEMORY2_CARD_TOUCH_HALF_H)
        return;
    if (dy > MEMORY2_CARD_TOUCH_HALF_H)
        return;

    m_selected_values[selection_index] = m_cards[card_index].value;
    m_selected_cards[m_selected_count] = card_index;
    m_selected_count++;
    m_cards[card_index].state = CARD_FLIP_UP;
    play_bank2_at_screen_x(NCS_SE_MGM_C_TURN, m_cards[card_index].x);

    if (m_input_seen != 0)
        return;
    m_input_seen++;
    mg_save_record_pair(m_credits, m_hud_score);
}

void dScMgMemory2_c::card_idle(int)
{ }

void dScMgMemory2_c::card_move(int card_index)
{
    int coordinate_index = card_index * 2;
    u16* positions = s_memory2_card_positions_per_difficulty[m_difficulty];
    int dx, dy, target_x, target_y;
    target_x = positions[coordinate_index];
    dx = target_x - (m_cards[card_index].x >> 12);
    target_y = positions[coordinate_index + 1];
    dy = target_y - (m_cards[card_index].y >> 12);

    m_cards[card_index].angle = CoreLib::atan2(dy, dx);

    {
        s16 tv = FX_CosIdx((u16)m_cards[card_index].angle >> 4);
        m_cards[card_index].x += FX_MUL(tv, m_cards[card_index].speed);
    }
    {
        s16 tv = FX_SinIdx((u16)m_cards[card_index].angle >> 4);
        m_cards[card_index].y += FX_MUL(tv, m_cards[card_index].speed);
    }

    if (dx < -MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY2_CARD_ARRIVE_RADIUS)
        return;

    m_cards[card_index].x = target_x << 12;
    m_cards[card_index].y = target_y << 12;
    *&m_cards[card_index].state = CARD_IDLE;
}

void dScMgMemory2_c::result_finish()
{
    update_cards();
    update_cursor();

    if (m_card_timer != 0) {
        m_card_timer--;
        return;
    }

    int touch_pressed = 0;
    int player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held != 0) {
        if (g_touch_info[player_slot].edge != 0) {
            touch_pressed = 1;
        }
    }
    if (touch_pressed == 0) {
        return;
    }

    sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);

    if (m_credits == 0) {
        for (int row = 0; row < s_memory2_result_rows_per_difficulty[m_difficulty]; row++) {
            int last_active_card = MEMORY2_NO_CARD;
            for (int column = 0; column < s_memory2_result_cols_per_difficulty[m_difficulty]; column++) {
                if (m_cards[row * s_memory2_result_cols_per_difficulty[m_difficulty] + column].active) {
                    last_active_card = column + row * s_memory2_result_cols_per_difficulty[m_difficulty];
                }
            }
            if (last_active_card != MEMORY2_NO_CARD) {
                m_cards[last_active_card].state = CARD_FLY_AWAY;
            }
        }
        m_message_visible = 0;
    }

    hide_cursor();
    m_state = STATE_EXIT;
}

void dScMgMemory2_c::result_turn_cards()
{
    if (m_card_timer) {
        m_card_timer--;
        return;
    }
    if (m_pairs_found >= m_target_pairs) {
        m_state = STATE_EXIT;
        m_card_timer = 0;
        return;
    }
    {
        int cards_to_reveal = 0;
        int card_index = 0;
        for (; card_index < CARD_NUM; card_index++) {
            if (m_cards[card_index].active != 0) {
                if (m_cards[card_index].state == CARD_SELECT) {
                    m_cards[card_index].state = CARD_FLIP_UP;
                    cards_to_reveal++;
                }
            }
        }
        if (cards_to_reveal <= MEMORY2_PAIR_SIZE) {
            Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL1);
        } else {
            Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL2);
        }
    }
    m_substate = RESULT_FINISH;
    show_cursor();
    m_card_timer = MEMORY2_FLIP_ALL_FRAMES;
}

void dScMgMemory2_c::result_reward()
{
    if (m_card_timer != 0) {
        m_card_timer--;
        if (m_card_timer != 0) {
            return;
        }
        if (m_pairs_found < m_target_pairs) {
            return;
        }
        mg_coins_start_payout(MEMORY2_COINS_PER_LIFE * (MEMORY2_MAX_MISSES - m_misses));
        return;
    }
    if (g_mg_coins_status == 1) {
        m_card_timer = 0;
        m_substate = RESULT_TURN_CARDS;
    }
}

void dScMgMemory2_c::result_wait()
{
    dScMgBase_c* scene;

    if (m_result_timer != 0) {
        m_result_timer--;
        if ((short)m_result_timer > 0)
            return;
        m_result_timer = 0;
        if (m_pairs_found >= m_target_pairs) {
            if (m_misses == 0)
                mg_set_perfect_banner();
            mg_set_shared_state(MG_STATE_WIN);
            scene = g_mg_scene;
            if (scene != 0) {
                if (scene->m_hud_score < MG_COUNTER_MAX)
                    scene->m_hud_score += 1;
                if (scene->m_hud_score > scene->m_best_hud_score)
                    scene->m_best_hud_score = scene->m_hud_score;
            }
            mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
            m_dealer.play_win();
        } else {
            mg_set_shared_state(MG_STATE_LOSE);
            scene = g_mg_scene;
            if (scene != 0) {
                if (scene->m_hud_score > 0)
                    scene->m_hud_score -= 1;
            }
            m_dealer.play_lose();
        }
    } else {
        m_prompt_enabled = 0;
        m_card_timer = MEMORY2_CARD_DELAY_FRAMES;
    }
}

void dScMgMemory2_c::round_reveal()
{
    unsigned short* timer;
    if (m_card_timer != 0) {
        timer = &m_card_timer;
        *timer = *timer - 1;
        if ((short)m_card_timer > 0) {
            return;
        }
        init_players();
        return;
    }
    {
        long i;
        for (i = 0; i < CARD_NUM; i++) {
            m_cards[i].state = CARD_SELECT;
        }
    }
    m_substate = ROUND_STEP_START;
    m_state = STATE_JUDGE_PAIRS;
}

void dScMgMemory2_c::round_wait_deal()
{
    int pending = 0;
    int card_index;
    int j;
    for (card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active != 0) {
            if (m_cards[card_index].state != CARD_IDLE) {
                pending++;
                break;
            }
        }
    }
    if (pending != 0)
        return;
    for (j = 0; j < CARD_NUM; j++)
        m_cards[j].state = CARD_SELECT;
    m_substate = ROUND_STEP_START;
    m_state = STATE_JUDGE_PAIRS;
}

void dScMgMemory2_c::round_ready_cards()
{
    int pending = 0;
    int card_index;
    int j;
    for (card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active != 0) {
            if (m_cards[card_index].state == CARD_SELECT)
                m_cards[card_index].state = CARD_IDLE;
        }
    }
    for (j = 0; j < CARD_NUM; j++) {
        if (m_cards[j].active != 0) {
            if (m_cards[j].state != CARD_IDLE) {
                pending++;
                break;
            }
        }
    }
    if (pending == 0)
        m_substate = ROUND_STEP_WAIT_DEAL;
}

void dScMgMemory2_c::round_hide_cards()
{
    int pending;
    int i;
    int j;
    if (m_preview_timer != 0) {
        m_preview_timer--;
        return;
    }
    for (i = 0; i < CARD_NUM; i++) {
        if (m_cards[i].active != 0) {
            if (m_cards[i].state == CARD_WAIT)
                m_cards[i].state = CARD_FLIP_DOWN;
        }
    }

    pending = 0;
    for (j = 0; j < CARD_NUM; j++) {
        if (m_cards[j].active != 0) {
            unsigned char card_state = m_cards[j].state;
            if ((card_state != CARD_IDLE) && (card_state != CARD_FLIP_DOWN)) {
                pending++;
                break;
            }
        }
    }

    if (pending == 0) {
        m_substate = ROUND_STEP_READY_CARDS;
    }
}

void dScMgMemory2_c::round_show_cards()
{
    int queued = 0;
    int shown = 0;
    int preview_index;

    for (preview_index = 0; preview_index < MEMORY2_NUM_PREVIEW_CARDS; preview_index++) {
        unsigned char card_index = m_preview_cards[preview_index];
        if (card_index == MEMORY2_NO_CARD)
            continue;
        if (m_cards[card_index].active != 0) {
            if (m_cards[card_index].state == CARD_IDLE) {
                m_cards[card_index].state = CARD_FLIP_UP;
                m_preview_cards[preview_index] = MEMORY2_NO_CARD;
                shown++;
            }
        } else {
            m_preview_cards[preview_index] = MEMORY2_NO_CARD;
        }
        queued++;
    }

    if (shown == 1)
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_LS);
    else if (shown == MEMORY2_PAIR_SIZE)
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL1);
    else if (shown >= 3)
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL2);
    if (queued != 0)
        return;
    m_substate = ROUND_STEP_HIDE_CARDS;
    m_preview_timer = m_difficulty * MEMORY2_PREVIEW_STEP_FRAMES + MEMORY2_PREVIEW_BASE_FRAMES;
}

void dScMgMemory2_c::round_deal_fourth()
{
    int card_index;

    if (m_deal_signals < MEMORY2_DEAL_SIGNALS_FOURTH) {
        return;
    }
    card_index = m_target_pairs * 2 - 1 - m_cards_dealt;
    m_cards[card_index].active = 1;
    m_cards_dealt++;
    if (m_cards_dealt >= s_memory2_fourth_deals_per_difficulty[m_difficulty]) {
        m_substate = ROUND_STEP_SHOW_CARDS;
    }
}

void dScMgMemory2_c::round_deal_hard()
{
    int card_index;
    if (m_deal_signals < MEMORY2_DEAL_SIGNALS_HARD) {
        return;
    }
    card_index = m_target_pairs * 2 - 1 - m_cards_dealt;
    m_cards[card_index].active = 1;
    m_cards_dealt++;
    if (m_cards_dealt >= s_memory2_hard_deals_per_mode[m_difficulty]) {
        if (m_difficulty == 1)
            m_substate = ROUND_STEP_SHOW_CARDS;
        else
            m_substate = ROUND_STEP_DEAL_FOURTH;
    }
}

void dScMgMemory2_c::round_deal_normal()
{
    int card_index;
    if (m_deal_signals < MEMORY2_DEAL_SIGNALS_NORMAL) {
        return;
    }
    card_index = m_target_pairs * 2 - 1 - m_cards_dealt;
    m_cards[card_index].active = 1;
    m_cards_dealt++;
    if (m_cards_dealt >= s_memory2_normal_deals_per_difficulty[m_difficulty]) {
        m_substate = ROUND_STEP_DEAL_HARD;
    }
}

void dScMgMemory2_c::round_deal_easy()
{
    int card_index;
    if (m_deal_signals < 1) {
        return;
    }
    card_index = m_target_pairs * 2 - 1 - m_cards_dealt;
    m_cards[card_index].active = 1;
    m_cards_dealt++;
    if (m_cards_dealt >= s_memory2_easy_deals_per_difficulty[m_difficulty]) {
        m_substate = ROUND_STEP_DEAL_NORMAL;
    }
}

void dScMgMemory2_c::round_start()
{
    m_deal_signals = 0;
    m_cards_dealt = 0;
    if (m_difficulty == 1)
        m_dealer.start_shuffle(MEMORY2_SHUFFLE_ROUNDS, MEMORY2_DEAL_SIGNALS_HARD, &m_deal_signals);
    else
        m_dealer.start_shuffle(MEMORY2_SHUFFLE_ROUNDS, MEMORY2_DEAL_SIGNALS_FOURTH, &m_deal_signals);
    m_dealer.m_reserved = 1;
    m_substate = ROUND_STEP_DEAL_EASY;
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
}

void dScMgMemory2_c::shuffle_cards()
{
    for (int card_index = 0; card_index < VALUE_NUM; card_index++)
        m_value_counts[card_index] = 0;
    for (int card_index = 0; card_index < MEMORY2_NUM_PREVIEW_CARDS; card_index++)
        m_preview_cards[card_index] = MEMORY2_NO_CARD;

    u8 difficulty = m_difficulty;
    if (difficulty == 0) {
        int card_index;
        for (card_index = 0; card_index < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_EASY; card_index++) {
            u32 card_value = 1 + MG_RAND(MEMORY2_PAIRS_EASY);
            for (;;) {
                if (m_value_counts[card_value] < MEMORY2_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = 1 + MG_RAND(MEMORY2_PAIRS_EASY);
            }
        }
        int position_index;
        for (position_index = 0; position_index < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_EASY; position_index++) {
            m_cards[position_index].x = FX32_CONST(128);
            m_cards[position_index].y = -FX32_CONST(128);
            m_cards[position_index].speed = FX32_CONST(8);
            m_cards[position_index].visible = 1;
            m_cards[position_index].state = 0;
        }
        choose_preview_cards();
        return;
    } else if (difficulty == 1) {
        int card_index;
        for (card_index = 0; card_index < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_MEDIUM; card_index++) {
            u32 card_value = 1 + MG_RAND(MEMORY2_PAIRS_MEDIUM);
            for (;;) {
                if (m_value_counts[card_value] < MEMORY2_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = 1 + MG_RAND(MEMORY2_PAIRS_MEDIUM);
            }
        }
        int position_index;
        for (position_index = 0; position_index < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_MEDIUM;
             position_index++) {
            m_cards[position_index].x = FX32_CONST(128);
            m_cards[position_index].y = -FX32_CONST(128);
            m_cards[position_index].speed = FX32_CONST(8);
            m_cards[position_index].visible = 1;
            m_cards[position_index].state = 0;
        }
        choose_preview_cards();
        return;
    } else {
        int card_index;
        for (card_index = 0; card_index < CARD_NUM; card_index++) {
            u32 card_value = 1 + MG_RAND(MEMORY2_PAIRS_HARD);
            for (;;) {
                if (m_value_counts[card_value] < MEMORY2_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = 1 + MG_RAND(MEMORY2_PAIRS_HARD);
            }
        }
        int position_index;
        for (position_index = 0; position_index < CARD_NUM; position_index++) {
            m_cards[position_index].x = FX32_CONST(128);
            m_cards[position_index].y = -FX32_CONST(128);
            m_cards[position_index].speed = FX32_CONST(8);
            m_cards[position_index].visible = 1;
            m_cards[position_index].state = 0;
        }
        choose_preview_cards();
        return;
    }
}

void dScMgMemory2_c::choose_preview_cards()
{
    int difficulty = m_difficulty;
    int preview_count = s_memory2_preview_count_per_difficulty[difficulty];
    int card_count = s_memory2_preview_time_per_difficulty[difficulty];
    int preview_index;
    for (preview_index = 0; preview_index < preview_count; preview_index++) {
        int card_index = MG_RAND(card_count);
        if (preview_index != 0) {
            int duplicate;
            int previous_index;
            do {
                duplicate = 0;
                for (previous_index = 0; previous_index < preview_index; previous_index++) {
                    if (card_index == m_preview_cards[previous_index]) {
                        duplicate++;
                        break;
                    }
                }
                if (duplicate == 0)
                    break;
                card_index = MG_RAND(card_count);
            } while (1);
        }
        m_preview_cards[preview_index] = card_index;
    }
}

void dScMgMemory2_c::reset_game()
{
    int i;
    int j;

    for (i = 0; i < CARD_NUM; i++) {
        m_cards[i].x = 0;
        m_cards[i].y = 0;
        m_cards[i].speed = 0;
        m_cards[i].angle = 0;
        m_cards[i].anim_timer = 0;
        m_cards[i].value = 0;
        m_cards[i].unused_flag = 0;
        m_cards[i].visible = 0;
        m_cards[i].active = 0;
        m_cards[i].state = 0;
        m_cards[i].frame = 0;
        m_cards[i].fly_away_started = 0;
    }
    for (j = 0; j < MEMORY2_NUM_PLAYERS; j++) {
        m_players[j].x = 0;
        m_players[j].y = 0;
        m_players[j].speed = 0;
        m_players[j].delay = 0;
        m_players[j].angle = 0;
        m_players[j].active = 0;
        m_players[j].dropped = 0;
        m_players[j].state = 0;
    }
    m_cursor.visible = 0;
    m_cursor.enabled = 0;
    m_cursor.frame = 0;
    m_state = MEMORY2_SETUP;
    m_substate = 0;
    m_round_timer = 0;
    m_card_timer = 0;
    m_result_timer = 0;
    m_pairs_found = 0;
    m_selected_count = 0;
    m_unused_count = 0;
    m_misses = 0;
    for (i = 0; i < MEMORY2_PAIR_SIZE; i++) {
        m_selected_values[i] = 0;
        m_selected_cards[i] = 0;
    }
    for (j = 0; j < VALUE_NUM; j++)
        m_value_counts[j] = 0;
    m_message_visible = 1;
    m_input_seen = 0;
}

void dScMgMemory2_c::state_exit()
{
    update_cards();
    if (m_card_timer)
        m_card_timer -= 1;
}

void dScMgMemory2_c::run_result()
{
    (this->*s_memory2_result_table[m_substate])();
}

void dScMgMemory2_c::state_judge()
{
    update_cards();
    judge_pair();
    check_finished();
}

void dScMgMemory2_c::run_play()
{
    int round_state = m_substate;
    (this->*s_memory2_round_table[round_state])();
    update_cards();
}

void dScMgMemory2_c::state_setup()
{
    setup_difficulty();
    shuffle_cards();
    free_gfx_slots_by_id(MG_BANNER_NONE);
    m_dealer.play_idle();
    m_state = STEP_PLAY_ROUND;
}

void dScMgMemory2_c::setup_difficulty()
{
    m_difficulty = MEMORY2_DIFFICULTY_EASY;
    m_target_pairs = MEMORY2_PAIRS_EASY;
    int score = m_hud_score;
    if (score >= MEMORY2_HARD_SCORE) {
        m_difficulty = MEMORY2_DIFFICULTY_HARD;
        m_target_pairs = MEMORY2_PAIRS_HARD;
        return;
    }
    if (score >= MEMORY2_MEDIUM_SCORE) {
        m_difficulty = 1;
        m_target_pairs = MEMORY2_PAIRS_MEDIUM;
    }
}

void dScMgMemory2_c::on_deal_done()
{
    mg_coins_place_bet(m_max_misses);
}

int dScMgMemory2_c::can_end_state(int)
{
    if (m_state == STATE_RESULT && m_substate == RESULT_WAIT) {
        if (m_dealer.is_idle() == 0)
            return 0;
        m_substate = RESULT_REWARD;
        free_gfx_slots_by_id(MG_BANNER_NONE);
    }
    return m_state == STATE_EXIT;
}

void dScMgMemory2_c::start_round(int)
{
    dScMgBase_c* scene;
    int miss_limit;
    reset_game();
    m_state = STATE_SETUP;
    scene = g_mg_scene;
    miss_limit = 0;
    if (scene != 0)
        miss_limit = scene->m_credits;
    if (miss_limit >= MEMORY2_MAX_MISSES)
        miss_limit = MEMORY2_MAX_MISSES;
    mg_coins_reset();
    g_mg_coins_show_delta = 1;
    m_max_misses = miss_limit;
}

s32 dScMgMemory2_c::render()
{
    camera_init_dealer_view(&m_camera);
    draw_credits(MEMORY2_CREDITS_X, MEMORY2_CREDITS_Y, 0);
    mg_coins_draw();
    draw_message();
    draw_cursor();
    draw_cards();
    m_dealer.draw_self();
    return 1;
}

s32 dScMgMemory2_c::behavior()
{
    (this->*s_memory2_state_table[m_state])();
    mg_coins_update();
    m_dealer.refresh_frame();
    return 1;
}

s32 dScMgMemory2_c::init_resources()
{
    void* art;
    void* palette;

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    load_card2_sub_bg3(this);
    art = load_file(s_memory2_card_ncg_by_language[get_game_language()]);
    palette = load_file(ASSET_D_2D_MG_CARD_NCL_BIN);
    decompress_lz16(art, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MEMORY2_OBJ_PLTT_BYTES);
    decompress_lz16(art, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(palette, 0, MEMORY2_OBJ_PLTT_BYTES);
    deallocate(art);
    deallocate(palette);
    g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    reset_game();
    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;
    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
    m_hud_score = mg_get_saved_record1();
    mg_coins_reset();
    g_mg_coins_show_delta = 1;
    m_max_misses = MEMORY2_MAX_MISSES;
    mg_set_top_screen_y_offset(MEMORY2_TOP_SCREEN_Y_OFFSET);
    mg_place_banners_on_top_screen();
    return 1;
}

void* d_sc_mg_memory2_c_class_init()
{
    return new dScMgMemory2_c;
}

extern "C" BaseSpawnInfo<void> g_profile_mg_memory_j = { d_sc_mg_memory2_c_class_init, 0x016b, 0x016b };

extern "C" OamEntry* s_mg_card_sprites[];

OamEntry* s_memory2_card_sprites[23] = {
    s_mg_card_sprites[0],  s_mg_card_sprites[1],  s_mg_card_sprites[2],  s_mg_card_sprites[11],
    s_mg_card_sprites[12], s_mg_card_sprites[13], s_mg_card_sprites[14], s_mg_card_sprites[3],
    s_mg_card_sprites[4],  s_mg_card_sprites[5],  s_mg_card_sprites[6],  s_mg_card_sprites[9],
    s_mg_card_sprites[10], s_mg_card_sprites[7],  s_mg_card_sprites[8],  s_mg_card_sprites[15],
    s_mg_card_sprites[16], s_mg_card_sprites[17], s_mg_card_sprites[18], s_mg_card_sprites[19],
    s_mg_card_sprites[20], s_mg_card_sprites[21], s_mg_card_sprites[22],
};
d_sc_mg_memory2_c_state s_memory2_state_table[5] = {
    &dScMgMemory2_c::state_setup, &dScMgMemory2_c::run_play,  &dScMgMemory2_c::state_judge,
    &dScMgMemory2_c::run_result, &dScMgMemory2_c::state_exit,
};
d_sc_mg_memory2_c_state s_memory2_round_table[10] = {
    &dScMgMemory2_c::round_start,      &dScMgMemory2_c::round_deal_easy,   &dScMgMemory2_c::round_deal_normal,
    &dScMgMemory2_c::round_deal_hard,  &dScMgMemory2_c::round_deal_fourth, &dScMgMemory2_c::round_show_cards,
    &dScMgMemory2_c::round_hide_cards, &dScMgMemory2_c::round_ready_cards, &dScMgMemory2_c::round_wait_deal,
    &dScMgMemory2_c::round_reveal,
};
d_sc_mg_memory2_c_state s_memory2_result_table[4] = {
    &dScMgMemory2_c::result_wait,
    &dScMgMemory2_c::result_reward,
    &dScMgMemory2_c::result_turn_cards,
    &dScMgMemory2_c::result_finish,
};
d_sc_mg_memory2_c_card_state s_memory2_card_table[7] = {
    &dScMgMemory2_c::card_move,     &dScMgMemory2_c::card_idle, &dScMgMemory2_c::card_select,
    &dScMgMemory2_c::card_flip_up,  &dScMgMemory2_c::card_wait, &dScMgMemory2_c::card_flip_down,
    &dScMgMemory2_c::card_fly_away,
};
d_sc_mg_memory2_c_card_state s_memory2_player_table[3] = {
    &dScMgMemory2_c::player_drop,
    &dScMgMemory2_c::player_move,
    &dScMgMemory2_c::player_wait,
};

short s_m_carlo_board_delay[16];
