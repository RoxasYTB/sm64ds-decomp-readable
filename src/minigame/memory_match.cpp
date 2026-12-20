enum DSMgMemoryAssetId {
    ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb,
    ASSET_D_2D_MG_CARD_NCG_BIN = 0x00ba,
    ASSET_D_2D_MG_CARD_S_NCG_BIN = 0x00bc,
    ASSET_D_2D_MG_CARD_F_NCG_BIN = 0x00b7,
    ASSET_D_2D_MG_CARD_G_NCG_BIN = 0x00b8,
    ASSET_D_2D_MG_CARD_I_NCG_BIN = 0x00b9
};

#define MEMORY_PLAYER_REST_X     12
#define MEMORY_PLAYER_REST_STEP  16
#define MEMORY_PLAYER_REST_Y     44
#define MEMORY_ARRIVE_RADIUS     3
#define MEMORY_CARD_ARRIVE_RADIUS 6
#define MEMORY_CARD_TOUCH_HALF_W 0x10
#define MEMORY_CARD_TOUCH_HALF_H 0x16
#define MEMORY_MAX_MISSES        3
#define MEMORY_COINS_PER_LIFE    6
#define MEMORY_FLIP_ALL_FRAMES   32
#define MEMORY_MESSAGE_X         0xe0
#define MEMORY_MESSAGE_Y         0x14
#define MEMORY_CURSOR_X          0xe0
#define MEMORY_CURSOR_Y          0xa0
#define MEMORY_CREDITS_X         0xc
#define MEMORY_CREDITS_Y         0xc
#define MEMORY_CURSOR_BLINK_FRAMES 20
#define MEMORY_DROP_STAGGER_FRAMES 16
#define MEMORY_RESULT_WAIT_FRAMES  64
#define MEMORY_CARD_DELAY_FRAMES   16
#define MEMORY_DIFFICULTY_EASY       0
#define MEMORY_DIFFICULTY_HARD       2
#define MEMORY_FLIP_TIME_MASK        0xff
#define MEMORY_PAIR_SIZE         2
#define MEMORY_FLIP_FRAMES       5
#define MEMORY_LAST_FLIP_FRAME   4
#define MEMORY_CARD_W            0x18
#define MEMORY_FLY_CATCHUP_PX    4
#define MEMORY_EASY_COLUMNS      4
#define MEMORY_EASY_ROWS         3
#define MEMORY_MEDIUM_ROWS       2
#define MEMORY_MEDIUM_COLUMNS    5
#define MEMORY_MEDIUM_FIRST_CARD 2
#define MEMORY_HARD_ROW0_LAST    6
#define MEMORY_HARD_ROW1_FIRST   7
#define MEMORY_PAIRS_EASY        4
#define MEMORY_PAIRS_MEDIUM      5
#define MEMORY_PAIRS_HARD        6
#define MEMORY_MEDIUM_SCORE      5
#define MEMORY_HARD_SCORE        10
#define MEMORY_DEAL_SIGNALS_NORMAL 2
#define MEMORY_DEAL_SIGNALS_HARD   3
#define MEMORY_SHUFFLE_ROUNDS    4
#define MEMORY_OBJ_PLTT_BYTES    0x100
#define MEMORY_TOP_SCREEN_Y_OFFSET 0x20

#include "minigame/memory_match.h"
#include "nitro/hw/io_registers.h"
#include "game/game_common.h"
#include "base_types.h"
#include "game/player/player_controls.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"

namespace CoreLib {
s16 atan2(s32, s32);
}

enum MemoryCardPhase {
    CARD_MOVING = 0,
    CARD_IDLE = 1,
    CARD_SELECTABLE = 2,
    CARD_FLIPPING_UP = 3,
    CARD_WAITING = 4,
    CARD_FLIPPING_DOWN = 5,
    CARD_FLYING_AWAY = 6
};

typedef void (dScMgMemory_c::*d_sc_mg_memory_c_state)();
typedef void (dScMgMemory_c::*d_sc_mg_memory_c_card_state)(int);
typedef void (dScMgMemory_c::*d_sc_mg_memory_c_player_state)(int);
extern "C" d_sc_mg_memory_c_state s_memory_result_table[];
extern "C" d_sc_mg_memory_c_state s_memory_state_table[];
extern d_sc_mg_memory_c_state s_memory_round_table[];
extern d_sc_mg_memory_c_card_state s_memory_card_table[];
extern "C" d_sc_mg_memory_c_player_state s_memory_player_table[];

extern "C" {
extern void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
extern u16 s_memory_card_frame_sprites[];
extern OamEntry* s_memory_card_sprites[];
extern unsigned short s_memory_flip_frame_times[];
extern void mg_save_record_pair(int first, int second);
extern u16* s_memory_card_positions_per_difficulty[];
extern short g_mg_coins_status;
extern void mg_set_shared_state(int state);
extern void mg_submit_score(int self);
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
void mg_coins_start_lose_one_more(void);
extern void mg_coins_start_payout(int);
extern void mg_set_perfect_banner(void);
void mg_coins_update(void);
void load_card2_sub_bg3(void*);
void mg_coins_reset(void);
void mg_place_banners_on_top_screen(void);

#pragma defer_codegen off

dScMgMemory_c::~dScMgMemory_c()
{ }

void dScMgMemory_c::draw_message()
{
    if (m_message_visible == 0)
        return;
    draw_score_tally(MEMORY_MESSAGE_X, MEMORY_MESSAGE_Y, 1);
}

void dScMgMemory_c::draw_cursor()
{
    if (m_cursor.enabled == 0)
        return;
    draw_blink_sprite(MEMORY_CURSOR_X, MEMORY_CURSOR_Y);
}

void dScMgMemory_c::update_cursor()
{
    if (m_cursor.visible == 0)
        return;

    {
        unsigned short* timer = &m_cursor.blink_timer;
        *timer = *timer + 1;
        if (*timer < MEMORY_CURSOR_BLINK_FRAMES)
            return;
        *timer = 0;
    }
    m_cursor.frame++;
    m_cursor.frame &= 1;
}

void dScMgMemory_c::show_cursor()
{
    m_cursor.visible = 1;
    m_cursor.enabled = 1;
    m_cursor.x = FX32_CONST(128);
    m_cursor.y = FX32_CONST(168);
    m_cursor.blink_timer = 0;
    m_cursor.frame = 0;
}

void dScMgMemory_c::hide_cursor()
{
    m_cursor.visible = 0;
    m_cursor.enabled = 0;
}

void dScMgMemory_c::player_wait(int)
{ }

void dScMgMemory_c::player_move(int player)
{
    int target_x = player * MEMORY_PLAYER_REST_STEP + MEMORY_PLAYER_REST_X;
    int dx, dy;

    dx = target_x - (m_players[player].x >> 12);
    dy = -MEMORY_PLAYER_REST_Y - (m_players[player].y >> 12);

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
    dy = -MEMORY_PLAYER_REST_Y - (m_players[player].y >> 12);

    if (dx < -MEMORY_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY_ARRIVE_RADIUS)
        return;

    m_players[player].x = target_x << 12;
    m_players[player].y = -FX32_CONST(44);
    m_players[player].state = PLAYER_WAIT;
}

void dScMgMemory_c::player_drop(int player)
{
    short* delay = &m_players[player].delay;
    if (*(unsigned short*)delay != 0) {
        *delay = *(unsigned short*)delay - 1;
        if (*delay < 0)
            *delay = 0;
        return;
    }
    m_players[player].x = FX32_CONST(12);
    m_players[player].y = FX32_CONST(12);
    m_players[player].dropped = 1;
    m_players[player].state = PLAYER_MOVE;
    m_players[player].speed = FX32_CONST(0.75);
}

void dScMgMemory_c::init_players()
{
    int marker_count;
    int player_index;
    int stagger;

    if (g_mg_scene != 0)
        marker_count = g_mg_scene->m_credits;
    else
        marker_count = 0;
    if (marker_count >= MEMORY_MAX_MISSES)
        marker_count = MEMORY_MAX_MISSES;

    player_index = 0;
    m_max_misses = (unsigned char)marker_count;
    if (marker_count <= 0)
        return;

    stagger = 0;
    do {
        m_players[player_index].active = 1;
        m_players[player_index].state = PLAYER_DROP;
        m_players[player_index].delay = stagger;
        player_index++;
        stagger += MEMORY_DROP_STAGGER_FRAMES;
    } while (player_index < marker_count);
}

inline int* word_at(char* p)
{
    return (int*)p;
}

void dScMgMemory_c::check_finished()
{
    if (m_pairs_found >= m_target_pairs) {
        m_result_timer = MEMORY_RESULT_WAIT_FRAMES;
        m_state = STATE_RESULT;
        m_substate = RESULT_WAIT;

        mg_save_record_pair(
                *word_at((char*)&m_credits) + (MEMORY_MAX_MISSES - m_misses) * MEMORY_COINS_PER_LIFE,
                m_hud_score + 1
        );
    }
    if (m_misses >= m_max_misses) {
        m_result_timer = MEMORY_RESULT_WAIT_FRAMES;
        m_state = STATE_RESULT;
        m_substate = RESULT_WAIT;
        mg_save_record_pair(m_credits, m_hud_score - 1);
    }
}

void dScMgMemory_c::judge_pair()
{
    int first, second;
    unsigned char *first_state, *second_state;
    if (m_selected_count < MEMORY_PAIR_SIZE)
        return;
    first = m_selected_cards[0];
    second = m_selected_cards[1];
    first_state = &m_cards[first].state;
    if (*first_state != CARD_WAITING)
        return;
    second_state = &m_cards[second].state;
    if (*second_state != CARD_WAITING)
        return;
    if (m_cards[first].value == m_cards[second].value) {
        m_cards[first].active = 0;
        m_cards[first].visible = 0;
        m_cards[second].active = 0;
        m_cards[second].visible = 0;
        sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
        Audio::play_bank2_2_d(NCS_SE_MGM_L_PAIR);
        m_pairs_found++;
        m_selected_count = 0;
    } else {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        m_misses++;
        mg_coins_start_lose_one_more();
        Audio::play_bank2_2_d(NCS_SE_MGM_L_NOPAIR);
        if (m_misses < m_max_misses) {
            *first_state = CARD_FLIPPING_DOWN;
            *second_state = CARD_FLIPPING_DOWN;
            m_selected_count = 0;
        }
    }
}

#pragma push

#pragma opt_propagation off
void dScMgMemory_c::draw_cards()
{
    char* raw = (char*)this;
    int card_index;
    int sprite_index, dimmed;
    char* card_base;

    card_base = raw;
    card_index = 0;
    do {
        dScMgMemory_c* card = (dScMgMemory_c*)card_base;
        if (card->m_cards[0].visible != 0) {
            dimmed = 0;
            if (m_state != STATE_JUDGE_PAIRS)
                dimmed = 1;
            sprite_index = s_memory_card_frame_sprites
                    [card->m_cards[0].value * MEMORY_FLIP_FRAMES + card->m_cards[0].frame];
            hud_render_sprite(
                    s_memory_card_sprites[sprite_index],
                    card->m_cards[0].x >> 12,
                    card->m_cards[0].y >> 12,
                    -1,
                    dimmed
            );
        }
        card_index += 1;
        card_base += sizeof(DMgMemoryCardC);
    } while (card_index < CARD_NUM);
}

#pragma pop

void dScMgMemory_c::update_cards()
{
    for (int card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active)
            (this->*s_memory_card_table[m_cards[card_index].state])(card_index);
    }
}

void dScMgMemory_c::card_fly_away(int card_index)
{
    m_cards[card_index].x -= FX32_CONST(16);
    if (m_cards[card_index].fly_away_started == 0) {
        if (m_difficulty == 1) {
            if (card_index == MEMORY_HARD_ROW0_LAST || card_index == CARD_NUM - 1) {
                m_cards[card_index].fly_away_started = 1;
            }
            int remaining = (card_index >= MEMORY_HARD_ROW1_FIRST) ? CARD_NUM - card_index
                                                                   : MEMORY_HARD_ROW1_FIRST - card_index;
            for (int i = 1; i < remaining; i++) {
                if (m_cards[card_index + i].active != 0) {
                    if (((m_cards[card_index].x - m_cards[card_index + i].x) >> 12)
                        <= MEMORY_FLY_CATCHUP_PX) {
                        m_cards[card_index].fly_away_started = 1;
                        m_cards[card_index + i].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        } else {
            if ((card_index & (MEMORY_EASY_COLUMNS - 1)) == MEMORY_EASY_COLUMNS - 1) {
                m_cards[card_index].fly_away_started = 1;
            }
            int remaining = MEMORY_EASY_COLUMNS - (card_index & (MEMORY_EASY_COLUMNS - 1));
            for (int i = 1; i < remaining; i++) {
                if (m_cards[card_index + i].active != 0) {
                    if (((m_cards[card_index].x - m_cards[card_index + i].x) >> 12)
                        <= MEMORY_FLY_CATCHUP_PX) {
                        m_cards[card_index].fly_away_started = 1;
                        m_cards[card_index + i].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        }
    }
    if ((m_cards[card_index].x >> 12) > -MEMORY_CARD_W) {
        return;
    }
    m_cards[card_index].active = 0;
    m_cards[card_index].visible = 0;
}

void dScMgMemory_c::card_flip_down(int card_index)
{
    unsigned short timer;
    m_cards[card_index].anim_timer += 1;
    timer = m_cards[card_index].anim_timer;
    if (timer < (s_memory_flip_frame_times[m_cards[card_index].frame] & MEMORY_FLIP_TIME_MASK))
        return;
    m_cards[card_index].anim_timer = 0;
    m_cards[card_index].frame -= 1;
    if (m_cards[card_index].frame == 0)
        m_cards[card_index].state = CARD_SELECTABLE;
}

void dScMgMemory_c::card_wait(int)
{ }

void dScMgMemory_c::card_flip_up(int card)
{
    ++m_cards[card].anim_timer;
    if (m_cards[card].anim_timer < (s_memory_flip_frame_times[m_cards[card].frame] & MEMORY_FLIP_TIME_MASK))
        return;
    m_cards[card].anim_timer = 0;
    ++m_cards[card].frame;
    if (m_cards[card].frame > MEMORY_LAST_FLIP_FRAME) {
        m_cards[card].frame = MEMORY_LAST_FLIP_FRAME;
        m_cards[card].state = CARD_WAITING;
    }
}

void dScMgMemory_c::card_select(int card)
{
    unsigned int selection_index = m_selected_count;
    unsigned int player_slot;
    int touch_pressed;
    int touch_delta_x;
    int touch_delta_y;
    if (selection_index >= MEMORY_PAIR_SIZE) {
        return;
    }
    player_slot = g_active_player_slot;
    touch_pressed = 0;
    if (g_touch_info[g_active_player_slot].held != 0) {
        if (g_touch_info[g_active_player_slot].edge != 0) {
            touch_pressed = 1;
        }
    }
    if (touch_pressed == 0) {
        return;
    }
    touch_delta_x = g_touch_info[player_slot].x - (m_cards[card].x >> 12);
    touch_delta_y = g_touch_info[player_slot].y - (m_cards[card].y >> 12);
    if (touch_delta_x < (-MEMORY_CARD_TOUCH_HALF_W)) {
        return;
    }
    if (touch_delta_x > MEMORY_CARD_TOUCH_HALF_W) {
        return;
    }
    if (touch_delta_y < (-MEMORY_CARD_TOUCH_HALF_H)) {
        return;
    }
    if (touch_delta_y > MEMORY_CARD_TOUCH_HALF_H) {
        return;
    }
    m_selected_values[selection_index] = m_cards[card].value;
    m_selected_cards[m_selected_count] = (u8)card;
    ++m_selected_count;
    m_cards[card].state = CARD_FLIPPING_UP;
    play_bank2_at_screen_x(NCS_SE_MGM_C_TURN, m_cards[card].x);
    if (m_input_seen != 0) {
        return;
    }
    ++m_input_seen;
    mg_save_record_pair(m_credits, m_hud_score);
}

void dScMgMemory_c::card_idle(int)
{ }

void dScMgMemory_c::card_move(int card)
{
    int position_index = card * 2;
    u16* positions = s_memory_card_positions_per_difficulty[m_difficulty];
    int dx, dy, target_x, target_y;
    target_x = positions[position_index];
    dx = target_x - (m_cards[card].x >> 12);
    target_y = positions[position_index + 1];
    dy = target_y - (m_cards[card].y >> 12);

    m_cards[card].angle = (u16)CoreLib::atan2(dy, dx);

    {
        fx16 c = FX_CosIdx((u16)m_cards[card].angle >> 4);
        m_cards[card].x += FX_MUL(c, m_cards[card].speed);
    }
    {
        fx16 s = FX_SinIdx((u16)m_cards[card].angle >> 4);
        m_cards[card].y += FX_MUL(s, m_cards[card].speed);
    }

    if (dx < -MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY_CARD_ARRIVE_RADIUS)
        return;

    m_cards[card].x = target_x << 12;
    m_cards[card].y = target_y << 12;
    m_cards[card].state = CARD_IDLE;
}

void dScMgMemory_c::result_finish()
{
    s32 player_slot;
    s32 five_card_row;
    s32 five_card_column;
    s32 four_card_row;
    s32 four_card_column;
    s32 touch_pressed;
    u16* timer;

    update_cards();
    update_cursor();

    if (m_card_timer != 0) {
        timer = &m_card_timer;
        *timer = (u16)(*timer - 1);
        return;
    }

    player_slot = g_active_player_slot;
    touch_pressed = 0;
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
        if (m_difficulty == 1) {
            for (five_card_row = 0; five_card_row < MEMORY_MEDIUM_ROWS; five_card_row++) {
                for (five_card_column = 0; five_card_column < MEMORY_MEDIUM_COLUMNS; five_card_column++) {
                    if (m_cards[five_card_row * MEMORY_MEDIUM_COLUMNS + five_card_column
                                + MEMORY_MEDIUM_FIRST_CARD]
                                .active
                        != 0) {
                        m_cards[five_card_row * MEMORY_MEDIUM_COLUMNS + five_card_column
                                + MEMORY_MEDIUM_FIRST_CARD]
                                .state
                                = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        } else {
            for (four_card_row = 0; four_card_row < MEMORY_EASY_ROWS; four_card_row++) {
                for (four_card_column = 0; four_card_column < MEMORY_EASY_COLUMNS; four_card_column++) {
                    if (m_cards[four_card_row * MEMORY_EASY_COLUMNS + four_card_column].active != 0) {
                        m_cards[four_card_row * MEMORY_EASY_COLUMNS + four_card_column].state
                                = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        }
        m_message_visible = 0;
    }

    hide_cursor();
    m_state = STATE_EXIT;
}

void dScMgMemory_c::result_turn_cards()
{
    int flipped;
    int card_index;
    if (m_card_timer != 0) {
        m_card_timer--;
        return;
    }
    if (m_pairs_found >= m_target_pairs) {
        m_state = STATE_EXIT;
        m_card_timer = 0;
        return;
    }
    flipped = 0;
    for (card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active != 0) {
            if (m_cards[card_index].state == CARD_SELECTABLE) {
                m_cards[card_index].state = CARD_FLIPPING_UP;
                flipped++;
            }
        }
    }
    if (flipped <= MEMORY_PAIR_SIZE)
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL1);
    else
        Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL2);
    m_substate = RESULT_FINISH;
    show_cursor();
    m_card_timer = MEMORY_FLIP_ALL_FRAMES;
}

void dScMgMemory_c::result_reward()
{
    if (m_card_timer != 0) {
        --m_card_timer;
        if (m_card_timer != 0)
            return;
        if (m_pairs_found < m_target_pairs)
            return;
        mg_coins_start_payout(MEMORY_COINS_PER_LIFE * (MEMORY_MAX_MISSES - m_misses));
        return;
    }
    if (g_mg_coins_status == 1) {
        m_card_timer = 0;
        m_substate = RESULT_TURN_CARDS;
    }
}

void dScMgMemory_c::result_wait()
{
    if (m_result_timer != 0) {
        m_result_timer -= 1;
        if ((short)m_result_timer <= 0) {
            m_result_timer = 0;
            if (m_pairs_found >= m_target_pairs) {
                if (m_misses == 0)
                    mg_set_perfect_banner();
                mg_set_shared_state(MG_STATE_WIN);
                if (m_hud_score < MG_COUNTER_MAX) {
                    m_hud_score++;
                }
                if (m_hud_score > m_best_hud_score)
                    m_best_hud_score = m_hud_score;
                mg_submit_score(g_mg_scene ? g_mg_scene->m_hud_score : 0);
                m_dealer.play_win();
            } else {
                mg_set_shared_state(MG_STATE_LOSE);
                if (m_hud_score > 0) {
                    m_hud_score--;
                }
                m_dealer.play_lose();
            }
        }
    } else {
        m_prompt_enabled = 0;
        m_card_timer = MEMORY_CARD_DELAY_FRAMES;
    }
}

void dScMgMemory_c::round_reveal()
{
    int card_index;
    unsigned short* timer;
    if (m_card_timer != 0) {
        timer = &m_card_timer;
        *timer = *timer - 1;
        if ((short)m_card_timer > 0)
            return;
        init_players();
        return;
    }
    for (card_index = 0; card_index < CARD_NUM; card_index++) {
        m_cards[card_index].state = CARD_SELECTABLE;
    }
    m_substate = ROUND_STEP_START;
    m_state = STATE_JUDGE_PAIRS;
}

void dScMgMemory_c::round_wait_deal()
{
    int waiting = 0;
    for (int card_index = 0; card_index < CARD_NUM; card_index++) {
        if (m_cards[card_index].active != 0) {
            if (m_cards[card_index].state != CARD_IDLE) {
                waiting++;
                break;
            }
        }
    }
    if (waiting != 0)
        return;
    for (int card_index = 0; card_index < CARD_NUM; card_index++) {
        m_cards[card_index].state = CARD_SELECTABLE;
    }
    m_substate = ROUND_STEP_START;
    m_state = STATE_JUDGE_PAIRS;
}

void dScMgMemory_c::round_deal_hard()
{
    if (m_deal_signals < MEMORY_DEAL_SIGNALS_HARD)
        return;
    m_cards[CARD_NUM - 1 - m_cards_dealt].active = 1;
    ++m_cards_dealt;
    if (m_cards_dealt >= CARD_NUM)
        m_substate = ROUND_STEP_WAIT_DEAL;
}

void dScMgMemory_c::round_deal_normal()
{
    u8 difficulty;
    if (m_deal_signals < MEMORY_DEAL_SIGNALS_NORMAL)
        return;
    m_cards[CARD_NUM - 1 - m_cards_dealt].active = 1;
    m_cards_dealt++;
    difficulty = m_difficulty;
    if (difficulty == 1) {
        if (m_cards_dealt >= MEMORY_PAIR_SIZE * MEMORY_PAIRS_MEDIUM)
            m_substate = ROUND_STEP_WAIT_DEAL;
        return;
    }
    if (m_cards_dealt < MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY)
        return;
    if (difficulty != 0)
        m_substate = ROUND_STEP_DEAL_HARD;
    else
        m_substate = ROUND_STEP_WAIT_DEAL;
}

void dScMgMemory_c::round_deal_easy()
{
    if (m_deal_signals < 1)
        return;
    m_cards[CARD_NUM - 1 - m_cards_dealt].active = 1;
    ++m_cards_dealt;
    if (m_difficulty == 1) {
        if (m_cards_dealt >= MEMORY_PAIRS_MEDIUM)
            m_substate = ROUND_STEP_DEAL_NORMAL;
    } else {
        if (m_cards_dealt >= MEMORY_PAIRS_EASY)
            m_substate = ROUND_STEP_DEAL_NORMAL;
    }
}

void dScMgMemory_c::round_start()
{
    m_deal_signals = 0;
    m_cards_dealt = 0;
    if (m_difficulty >= MEMORY_DIFFICULTY_HARD)
        m_dealer.start_shuffle(MEMORY_SHUFFLE_ROUNDS, MEMORY_DEAL_SIGNALS_HARD, &m_deal_signals);
    else
        m_dealer.start_shuffle(MEMORY_SHUFFLE_ROUNDS, MEMORY_DEAL_SIGNALS_NORMAL, &m_deal_signals);
    m_dealer.m_reserved = 1;
    m_substate = ROUND_STEP_DEAL_EASY;
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
}

void dScMgMemory_c::shuffle_cards()
{
    int card_value;

    for (int i = 0; i < VALUE_NUM; i++)
        m_value_counts[i] = 0;

    if (m_difficulty == 0) {
        for (int card_index = CARD_NUM - MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY; card_index < CARD_NUM;
             card_index++) {
            card_value = MG_RAND(MEMORY_PAIRS_EASY) + 1;
            for (;;) {
                if (m_value_counts[card_value] < MEMORY_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = MG_RAND(MEMORY_PAIRS_EASY) + 1;
            }
        }
        for (int card_index = CARD_NUM - MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY; card_index < CARD_NUM;
             card_index++) {
            m_cards[card_index].x = FX32_CONST(128);
            m_cards[card_index].y = -FX32_CONST(128);
            m_cards[card_index].speed = FX32_CONST(8);
            m_cards[card_index].visible = 1;
            m_cards[card_index].state = CARD_MOVING;
        }
    } else if (m_difficulty == 1) {
        for (int card_index = MEMORY_MEDIUM_FIRST_CARD; card_index < CARD_NUM; card_index++) {
            card_value = MG_RAND(MEMORY_PAIRS_MEDIUM) + 1;
            for (;;) {
                if (m_value_counts[card_value] < MEMORY_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = MG_RAND(MEMORY_PAIRS_MEDIUM) + 1;
            }
        }
        for (int card_index = MEMORY_MEDIUM_FIRST_CARD; card_index < CARD_NUM; card_index++) {
            m_cards[card_index].x = FX32_CONST(128);
            m_cards[card_index].y = -FX32_CONST(128);
            m_cards[card_index].speed = FX32_CONST(8);
            m_cards[card_index].visible = 1;
            m_cards[card_index].state = CARD_MOVING;
        }
    } else {
        for (int card_index = 0; card_index < CARD_NUM; card_index++) {
            card_value = MG_RAND(MEMORY_PAIRS_HARD) + 1;
            for (;;) {
                if (m_value_counts[card_value] < MEMORY_PAIR_SIZE) {
                    m_cards[card_index].value = card_value;
                    m_value_counts[card_value]++;
                    break;
                }
                card_value = MG_RAND(MEMORY_PAIRS_HARD) + 1;
            }
        }
        for (int card_index = 0; card_index < CARD_NUM; card_index++) {
            m_cards[card_index].x = FX32_CONST(128);
            m_cards[card_index].y = -FX32_CONST(128);
            m_cards[card_index].speed = FX32_CONST(8);
            m_cards[card_index].visible = 1;
            m_cards[card_index].state = CARD_MOVING;
        }
    }
}

void dScMgMemory_c::reset_game()
{
    int i;
    int j;
    i = 0;
    do {
        m_cards[i].x = 0;
        m_cards[i].y = 0;
        m_cards[i].speed = 0;
        m_cards[i].angle = 0;
        m_cards[i].anim_timer = 0;
        m_cards[i].value = 0;
        m_cards[i].unused_flag = 0;
        m_cards[i].visible = 0;
        m_cards[i].active = 0;
        m_cards[i].state = CARD_MOVING;
        m_cards[i].frame = 0;
        m_cards[i].fly_away_started = 0;
        i++;
    } while (i < CARD_NUM);
    j = 0;
    do {
        m_players[j].x = 0;
        m_players[j].y = 0;
        m_players[j].speed = 0;
        m_players[j].delay = 0;
        m_players[j].angle = 0;
        m_players[j].active = 0;
        m_players[j].dropped = 0;
        m_players[j].state = PLAYER_DROP;
        j++;
    } while (j < MEMORY_MAX_MISSES);
    m_cursor.visible = 0;
    m_cursor.enabled = 0;
    m_cursor.frame = 0;
    m_state = STATE_SETUP;
    m_substate = ROUND_STEP_START;
    m_round_timer = 0;
    m_card_timer = 0;
    m_result_timer = 0;
    m_pairs_found = 0;
    m_selected_count = 0;
    m_unused_count = 0;
    m_misses = 0;
    i = 0;
    do {
        m_selected_values[i] = 0;
        m_selected_cards[i] = 0;
        i++;
    } while (i < MEMORY_PAIR_SIZE);
    j = 0;
    do {
        m_value_counts[j] = 0;
        j++;
    } while (j < VALUE_NUM);
    m_message_visible = 1;
    m_input_seen = 0;
}

void dScMgMemory_c::state_exit()
{
    update_cards();
    if (m_card_timer)
        m_card_timer -= 1;
}

void dScMgMemory_c::run_result()
{
    (this->*s_memory_result_table[m_substate])();
}

void dScMgMemory_c::state_judge()
{
    update_cards();
    judge_pair();
    check_finished();
}

void dScMgMemory_c::run_play()
{
    (this->*s_memory_round_table[m_substate])();
    update_cards();
}

void dScMgMemory_c::state_setup()
{
    setup_difficulty();
    shuffle_cards();
    free_gfx_slots_by_id(MG_BANNER_NONE);
    m_dealer.play_idle();
    m_state = STEP_PLAY_ROUND;
}

void dScMgMemory_c::setup_difficulty()
{
    m_difficulty = MEMORY_DIFFICULTY_EASY;
    m_target_pairs = MEMORY_PAIRS_EASY;
    int score = m_hud_score;
    if (score >= MEMORY_HARD_SCORE) {
        m_difficulty = MEMORY_DIFFICULTY_HARD;
        m_target_pairs = MEMORY_PAIRS_HARD;
        return;
    }
    if (score >= MEMORY_MEDIUM_SCORE) {
        m_difficulty = 1;
        m_target_pairs = MEMORY_PAIRS_MEDIUM;
    }
}

void dScMgMemory_c::on_deal_done()
{
    mg_coins_place_bet(m_max_misses);
}

int dScMgMemory_c::can_end_state(int)
{
    if (m_state == STATE_RESULT && m_substate == RESULT_WAIT) {
        if (m_dealer.is_idle() == 0)
            return 0;
        m_substate = RESULT_REWARD;
        free_gfx_slots_by_id(MG_BANNER_NONE);
    }
    return m_state == STATE_EXIT;
}

void dScMgMemory_c::start_round(int)
{
    dScMgBase_c* scene;
    int miss_limit;
    reset_game();
    m_state = STATE_SETUP;
    scene = g_mg_scene;
    miss_limit = 0;
    if (scene != 0)
        miss_limit = scene->m_credits;
    if (miss_limit >= MEMORY_MAX_MISSES)
        miss_limit = MEMORY_MAX_MISSES;
    ((void (*)(void*))mg_coins_reset)(scene);
    g_mg_coins_show_delta = 1;
    m_max_misses = (unsigned char)miss_limit;
}

s32 dScMgMemory_c::render()
{
    camera_init_dealer_view(&m_camera);
    draw_credits(MEMORY_CREDITS_X, MEMORY_CREDITS_Y, 0);
    mg_coins_draw();
    draw_message();
    draw_cursor();
    draw_cards();
    m_dealer.draw_self();
    return 1;
}

s32 dScMgMemory_c::behavior()
{
    (this->*s_memory_state_table[m_state])();
    mg_coins_update();
    m_dealer.refresh_frame();
    return 1;
}

s32 dScMgMemory_c::init_resources()
{
    void* tiles;
    void* palette;

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    load_card2_sub_bg3(this);
    tiles = load_file(s_memory_card_ncg_by_language[get_game_language()]);
    palette = load_file(ASSET_D_2D_MG_CARD_NCL_BIN);
    decompress_lz16(tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MEMORY_OBJ_PLTT_BYTES);
    decompress_lz16(tiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(palette, 0, MEMORY_OBJ_PLTT_BYTES);
    deallocate(tiles);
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
    m_max_misses = MEMORY_MAX_MISSES;
    mg_set_top_screen_y_offset(MEMORY_TOP_SCREEN_Y_OFFSET);
    mg_place_banners_on_top_screen();
    return 1;
}

dScMgMemory_c* d_sc_mg_memory_c_class_init()
{
    return new dScMgMemory_c;
}

extern "C" OamEntry* s_mg_card_sprites[];

OamEntry* s_memory_card_sprites[15] = {
    s_mg_card_sprites[0],  s_mg_card_sprites[1],  s_mg_card_sprites[2],  s_mg_card_sprites[11],
    s_mg_card_sprites[12], s_mg_card_sprites[13], s_mg_card_sprites[14], s_mg_card_sprites[3],
    s_mg_card_sprites[4],  s_mg_card_sprites[5],  s_mg_card_sprites[6],  s_mg_card_sprites[9],
    s_mg_card_sprites[10], s_mg_card_sprites[7],  s_mg_card_sprites[8],
};
d_sc_mg_memory_c_state s_memory_state_table[5] = {
    &dScMgMemory_c::state_setup, &dScMgMemory_c::run_play,  &dScMgMemory_c::state_judge,
    &dScMgMemory_c::run_result, &dScMgMemory_c::state_exit,
};
d_sc_mg_memory_c_state s_memory_round_table[6] = {
    &dScMgMemory_c::round_start,     &dScMgMemory_c::round_deal_easy, &dScMgMemory_c::round_deal_normal,
    &dScMgMemory_c::round_deal_hard, &dScMgMemory_c::round_wait_deal, &dScMgMemory_c::round_reveal,
};
d_sc_mg_memory_c_state s_memory_result_table[4] = {
    &dScMgMemory_c::result_wait,
    &dScMgMemory_c::result_reward,
    &dScMgMemory_c::result_turn_cards,
    &dScMgMemory_c::result_finish,
};
d_sc_mg_memory_c_card_state s_memory_card_table[7] = {
    &dScMgMemory_c::card_move,     &dScMgMemory_c::card_idle, &dScMgMemory_c::card_select,
    &dScMgMemory_c::card_flip_up,  &dScMgMemory_c::card_wait, &dScMgMemory_c::card_flip_down,
    &dScMgMemory_c::card_fly_away,
};
d_sc_mg_memory_c_player_state s_memory_player_table[3] = {
    &dScMgMemory_c::player_drop,
    &dScMgMemory_c::player_move,
    &dScMgMemory_c::player_wait,
};

extern "C" BaseSpawnInfo<dScMgMemory_c> g_profile_mg_memory = { d_sc_mg_memory_c_class_init, 0x016a, 0x016a };

extern "C" {
u16 s_memory_card_positions_easy[24] = { 224, 160, 160, 160, 96,  160, 32,  160, 224, 136, 160, 136,
                                         96,  136, 32,  136, 224, 64,  160, 64,  96,  64,  32,  64 };
u16 s_memory_card_positions_normal[24] = { 200, 160, 136, 160, 224, 136, 176, 136, 128, 136, 80, 136,
                                           32,  136, 224, 64,  176, 64,  128, 64,  80,  64,  32, 64 };
u16 s_memory_card_positions_hard[24] = { 209, 160, 155, 160, 101, 160, 47,  160, 209, 104, 155, 104,
                                         101, 104, 47,  104, 209, 48,  155, 48,  101, 48,  47,  48 };
u16* s_memory_card_positions_per_difficulty[3]
        = { s_memory_card_positions_easy, s_memory_card_positions_normal, s_memory_card_positions_hard };

u16 s_memory_flip_frame_times[6] = { 8, 6, 4, 6, 24, 24 };
int s_memory_card_ncg_by_language[5] = { ASSET_D_2D_MG_CARD_NCG_BIN,
                                         ASSET_D_2D_MG_CARD_S_NCG_BIN,
                                         ASSET_D_2D_MG_CARD_F_NCG_BIN,
                                         ASSET_D_2D_MG_CARD_G_NCG_BIN,
                                         ASSET_D_2D_MG_CARD_I_NCG_BIN };
u16 s_memory_card_frame_sprites[35] = { 0, 0, 0, 0, 0, 0,  1, 2, 4, 3, 0,  1,  2, 6, 5, 0,  1, 2,
                                        8, 7, 0, 1, 2, 10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13 };
}
