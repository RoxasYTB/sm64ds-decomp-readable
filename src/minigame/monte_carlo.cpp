enum DSMgMCarloAssetId {
    ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb
};

#define MCARLO_BOARD_COLS   5
#define MCARLO_BOARD_CARDS  20
#define MCARLO_NUM_FACES    8
#define MCARLO_DECK_CARDS   80
#define MCARLO_CARD_STEP_X  32
#define MCARLO_BOARD_LEFT   0x30
#define MCARLO_ROW_STEP_Y   0x30
#define MCARLO_BOARD_ROWS   4
#define MCARLO_TOP_SCREEN_Y_OFFSET 0x20
#define MCARLO_OBJ_PLTT_BYTES 0x100
#define MCARLO_FLIP_DELAY_FRAMES 16
#define MCARLO_HALF_SECOND_FRAMES 30
#define MCARLO_REVEAL_FROM  10
#define MCARLO_REVEAL_TO    18
#define MCARLO_REVEAL_COUNT 2
#define MCARLO_CREDITS_X    0xc
#define MCARLO_CREDITS_Y    0xc
#define MCARLO_TALLY_X      0xe0
#define MCARLO_TALLY_Y      0x14
#define MCARLO_DECK_X       0xe8
#define MCARLO_DECK_NUMBER_Y 0x28
#define MCARLO_DECK_ICON_Y  0x18
#define MCARLO_DECK_PILE_X  0x70
#define MCARLO_DEAL_SPEED   0x124
#define MCARLO_ADJACENT     2
#define MCARLO_TOUCH_X_MIN  7
#define MCARLO_TOUCH_X_END  0x28
#define MCARLO_TOUCH_Y_END  0x31
#define MCARLO_PAIR_DELAY_FRAMES 32
#define MCARLO_BLINK_BIT    8
#define MCARLO_FLIP_FRAMES  5
#define MCARLO_SPRITE_CENTER 24
#define MCARLO_MEDIUM_STARS 5
#define MCARLO_HARD_STARS   10

#include "minigame/monte_carlo.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "minigame/picture_poker.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"
extern "C" void free_gfx_slots_by_id(int);
extern "C" void hud_render_sprite(OamEntry* attr, int, int, int, int);
extern "C" s32 get_game_language(void);
void mg_coins_reset(void);
void mg_coins_update(void);
void mg_coins_draw(void);
void mg_coins_start_payout(int);

enum MemoryFlipState {
    CARD_WAITING = 0,
    CARD_ENTERING = 1,
    CARD_IDLE = 2,
    CARD_SELECTED = 3,
    CARD_MOVING = 4,
    CARD_LEAVING = 5
};

extern dMgMCarloCardObj_c* s_m_carlo_first_pick;
extern dMgMCarloCardObj_c* s_m_carlo_cards;
extern dMgMCarloCardObj_c* s_m_carlo_cards_tail;
extern dMgMCarloCardObj_c* s_m_carlo_second_pick;
extern short s_m_carlo_board_delay[];

extern int s_m_carlo_card_total;

extern int s_m_carlo_deal_progress;

extern int s_m_carlo_cards_moving;

extern int s_m_carlo_cols;

extern int s_m_carlo_rows;

extern int s_m_carlo_payout;

extern int s_m_carlo_deck_size;

int s_m_carlo_face_counts[8] = {
    10, 10, 10, 10, 10, 10, 10, 10,
};
extern int g_global_timer;

unsigned short s_m_carlo_card_frame_sprites[46] = {
    0,  0, 0, 0, 0, 0,  1,  2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2, 8, 7, 0,  1,  2,
    10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0, 1, 2, 16, 15, 0, 1, 2, 18, 17, 0,
};

extern OamEntry* s_mg_card_sprites[];

extern OamEntry* s_m_carlo_card_sprites[];
extern int s_mg_coins_bet_placed;

extern "C" {
void mg_coins_draw(void);
}
extern "C" void dealer_draw(void* self);
int dealer_is_idle(CardDealer* dealer);
extern "C" {
void mg_coins_update(void);
}
void dealer_start_shuffle(CardDealer* dealer, int unused, short count, s16* counter);
extern "C" {
void mg_coins_reset(void);

void mg_coins_start_payout(int count);
}

extern unsigned short g_mg_coins_status;
void load_card2_sub_bg3(void*);
extern "C" {
extern void* load_file(int handle);

extern void decompress_lz16(void* src, void* dst);
}
extern "C" int dealer_load(char* c);

extern unsigned char g_main_screen_layers;

extern unsigned char g_sub_screen_layers;

dMgMCarloCardObj_c::dMgMCarloCardObj_c()
    : m_prev(0)
    , m_next(0)
{ }

void* d_sc_mg_m_carlo_c_class_init()
{
    return new dScMgMCarlo_c;
}

s32 dScMgMCarlo_c::init_resources()
{
    void* tile_data;
    void* palette_data;

    mg_set_top_screen_y_offset(MCARLO_TOP_SCREEN_Y_OFFSET);
    load_card2_sub_bg3(this);
    tile_data = load_file(s_m_carlo_card_ncg_by_language[get_game_language()]);
    palette_data = load_file(ASSET_D_2D_MG_CARD_NCL_BIN);
    decompress_lz16(tile_data, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(palette_data, 0, MCARLO_OBJ_PLTT_BYTES);
    deallocate(tile_data);
    deallocate(palette_data);

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);
    G2S_SetBG1Priority(0);
    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;

    mg_place_banners_on_top_screen();
    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
    {
        int score = mg_get_saved_record1();
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = score;
    }
    start_round(-1);
    this->m_round_timer = 0;
    return 1;
}

void dScMgMCarlo_c::start_round(int arg)
{
    setup_board(m_array);
    s_m_carlo_pick_allowed = 0;
    m_round_progress = 0;
    m_dealer.m_reserved = 1;
    m_dealer.start_shuffle(4, 4, &m_round_progress);
    m_dealer.m_hand = 1;
    m_round_timer = 0;
    m_round_state = STEP_START_PROMPT;
    mg_coins_reset();
    g_mg_coins_show_delta = 1;
}

int dScMgMCarlo_c::can_end_state(int mode)
{
    switch (m_round_state) {
        case STEP_FREE_GFX:
            free_gfx_slots_by_id(MG_BANNER_NONE);
            m_round_state += 1;
            break;
        case STEP_WAIT_DEALER:
            if (m_dealer.is_idle() != 0) {
                int dealt = s_m_carlo_card_total;
                if (dealt != 0) {
                    mg_coins_start_spend(dealt);
                    m_round_timer = -1;
                } else {
                    mg_coins_start_payout(s_m_carlo_payout);
                }
                m_round_progress = 0;
                m_round_state += 1;
            }
            break;
        case STEP_HIDE_CARDS: {
            dMgMCarloCardObj_c* head = s_m_carlo_cards;
            if (head != 0 && head->m_visible != 0) {
                if (approach_linear2(m_round_timer, 0, 1) != 0) {
                    dMgMCarloCardObj_c* card;
                    int card_index;
                    int hidden_cards;
                    m_round_timer = MCARLO_FLIP_DELAY_FRAMES;
                    hidden_cards = m_round_progress;
                    card = s_m_carlo_cards_tail;
                    for (card_index = 0; card_index < hidden_cards; card_index++) {
                        if (card == 0)
                            break;
                        card = card->m_prev;
                    }
                    if (card != 0)
                        card->m_visible = 0;
                    m_round_progress += 1;
                }
            } else {
                if (g_mg_coins_status <= 1)
                    m_round_state += 1;
            }
            break;
        }
        case STEP_FLIP_CARDS: {
            dScMgBase_c* active = g_mg_scene;
            if ((active != 0 ? active->m_credits : 0) != 0)
                return 1;
            dScMgMCarlo_c::flip_dealt_cards();
            m_round_timer = MCARLO_HALF_SECOND_FRAMES;
            m_round_state += 1;
            break;
        }
        case STEP_EXIT_DELAY:
            if (approach_linear2(m_round_timer, 0, 1) != 0)
                return 1;
            break;
    }
    return 0;
}

static inline int has_selected_pair()
{
    return s_m_carlo_first_pick != 0 && s_m_carlo_second_pick != 0;
}

s32 dScMgMCarlo_c::behavior()
{
    switch (m_round_state) {
        case STEP_START_PROMPT:
            m_round_state++;
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
        case STEP_INITIAL_DEAL:
            s_m_carlo_deal_progress = m_round_progress * MCARLO_BOARD_COLS << 12;
            if (m_round_progress == MCARLO_BOARD_ROWS) {
                if (dScMgMCarlo_c::board_busy() == 0) {
                    m_round_progress = 0;
                    m_round_state++;
                }
            }
            break;
        case STEP_PLAY_ROUND:
            if (dScMgMCarlo_c::board_ready() == 0) {
                int visible_cards;
                if (s_m_carlo_pick_allowed == 1)
                    s_m_carlo_pick_allowed = 0;
                visible_cards = s_m_carlo_deal_progress >> 12;
                if (s_m_carlo_deck_size != 0 && visible_cards > MCARLO_REVEAL_FROM
                    && visible_cards <= MCARLO_REVEAL_TO && m_dealer.is_idle() != 0) {
                    m_round_progress = 0;
                    m_dealer.m_reserved = 0;
                    m_dealer.start_reveal(MCARLO_REVEAL_COUNT, &m_round_progress);
                    if (s_m_carlo_deck_size == MCARLO_REVEAL_COUNT)
                        m_dealer.m_hand = 0;
                } else {
                    int reveal_limit = m_round_progress + MCARLO_REVEAL_TO;
                    if (visible_cards >= reveal_limit) {
                        if (!has_selected_pair())
                            s_m_carlo_deal_progress = reveal_limit << 12;
                    }
                }
            } else {
                if (s_m_carlo_pick_allowed == 0) {
                    if (dScMgMCarlo_c::has_removable_pair() != 0) {
                        s_m_carlo_pick_allowed = 1;
                    } else {
                        if (s_m_carlo_card_total != 0) {
                            if (m_dealer.m_hand == 1) {
                                m_dealer.m_hand = 0;
                            } else if (m_dealer.is_idle_at_rest() != 0) {
                                {
                                    dScMgBase_c* active = g_mg_scene;
                                    if (active != 0) {
                                        if (active->m_hud_score > 0)
                                            active->m_hud_score = active->m_hud_score - 1;
                                    }
                                }
                                m_dealer.play_lose();
                                mg_set_shared_state(MG_STATE_LOSE);
                                {
                                    int dealt = s_m_carlo_card_total;
                                    dScMgBase_c* active = g_mg_scene;
                                    int credits_left = ((active != 0) ? active->m_credits : 0) - dealt;
                                    int score = (active != 0) ? active->m_hud_score : 0;
                                    mg_save_record_pair(credits_left, score);
                                }
                                m_prompt_enabled = 0;
                                m_round_state++;
                            }
                        } else {
                            {
                                dScMgBase_c* active = g_mg_scene;
                                if (active != 0) {
                                    if (active->m_hud_score < MG_COUNTER_MAX)
                                        active->m_hud_score = active->m_hud_score + 1;
                                    if (active->m_hud_score > active->m_best_hud_score)
                                        active->m_best_hud_score = active->m_hud_score;
                                }
                            }
                            mg_submit_score(m_hud_score);
                            m_dealer.play_win();
                            mg_set_shared_state(MG_STATE_WIN);
                            {
                                dScMgBase_c* active = g_mg_scene;
                                int credits = (active != 0) ? active->m_credits : 0;
                                mg_save_record_pair(
                                        s_m_carlo_payout + credits, (active != 0) ? active->m_hud_score : 0
                                );
                            }
                            m_prompt_enabled = 0;
                            m_round_state++;
                        }
                        s_m_carlo_pick_allowed = 0;
                    }
                }
            }
            break;
    }

    mg_coins_update();
    m_dealer.refresh_frame();
    dScMgMCarlo_c::update_board();
    return 1;
}

s32 dScMgMCarlo_c::render()
{
    camera_init_dealer_view(&m_camera);
    draw_credits(MCARLO_CREDITS_X, MCARLO_CREDITS_Y, 0);
    mg_coins_draw();
    draw_score_tally(MCARLO_TALLY_X, MCARLO_TALLY_Y, 1);

    {
        dMgMCarloCardObj_c* card = s_m_carlo_cards_tail;
        int card_index = 0;
        for (;;) {
            if (card == 0)
                break;
            if (card->m_step.y > 0)
                card->render();
            card_index++;
            card = card->m_prev;
            if (card_index >= MCARLO_BOARD_CARDS)
                break;
        }
    }
    {
        int card_index = 0;
        dMgMCarloCardObj_c* card = s_m_carlo_cards_tail;
        for (;;) {
            if (card == 0)
                break;
            if (card->m_step.y == 0)
                card->render();
            card_index++;
            card = card->m_prev;
            if (card_index >= MCARLO_BOARD_CARDS)
                break;
        }
    }
    render_hud();
    m_dealer.draw_self();
    return 1;
}

void dScMgMCarlo_c::render_hud(void)
{
    int deck = s_m_carlo_deck_size;
    if (deck == 0)
        return;
    mg_draw_number(MCARLO_DECK_X, MCARLO_DECK_NUMBER_Y, deck, -1, -1, 0, 0);
    hud_render_sprite(s_m_carlo_hud_sprite, MCARLO_DECK_X, MCARLO_DECK_ICON_Y, -1, -1);
}

void dMgMCarloCardObj_c::init(int slot)
{
    m_slot = (short)slot;
    if (slot >= MCARLO_BOARD_CARDS) {
        m_deal_delay = 1;
    } else {
        m_deal_delay = (short)((slot % MCARLO_BOARD_COLS) * 2 + 1);
    }
    m_lift = 0;
    if (slot == MCARLO_BOARD_CARDS - 1)
        s_m_carlo_cards_tail = this;
    m_visible = 1;
    m_step.x = 0;
    m_step.y = 0;
    m_state = CARD_WAITING;
    m_next = 0;
    m_prev = m_next;
}

void dMgMCarloCardObj_c::deal_in(int slot)
{
    FxVec2 delta;

    if (slot >= MCARLO_BOARD_CARDS) {
        return;
    }

    if (m_slot >= MCARLO_BOARD_CARDS) {
        m_pos.x = (MCARLO_DECK_PILE_X - ((s_m_carlo_deck_size >> 2) << 1)) << 12;
        m_pos.y = -FX32_CONST(48);
        s_m_carlo_cards_tail = this;
        m_state = CARD_ENTERING;
    } else if (m_state == CARD_WAITING) {
        m_pos.x = (MCARLO_DECK_PILE_X - ((s_m_carlo_deck_size >> 2) << 1)) << 12;
        m_pos.y = -FX32_CONST(48);
        m_state = CARD_MOVING;
        s_m_carlo_cards_moving++;
    } else {
        m_state = CARD_MOVING;
        s_m_carlo_cards_moving++;
    }

    m_target.x = ((slot % MCARLO_BOARD_COLS) * MCARLO_CARD_STEP_X + MCARLO_BOARD_LEFT) << 12;
    m_target.y = ((slot / MCARLO_BOARD_COLS) * MCARLO_ROW_STEP_Y) << 12;
    m_slot = (short)slot;

    delta.set_diff(&m_target, &m_pos);
    m_step = delta;
    m_step.scale_by(MCARLO_DEAL_SPEED);

    if (m_step.x < 0) {
        m_step.x = -m_step.x;
    }
    if (m_step.y < 0) {
        m_step.y = -m_step.y;
    }
}

void dMgMCarloCardObj_c::flip_away(int slot)
{
    m_deal_delay = (short)((MCARLO_BOARD_COLS - 1 - slot % MCARLO_BOARD_COLS) * 2);
    m_state = CARD_LEAVING;
}

int dMgMCarloCardObj_c::is_pair_with(dMgMCarloCardObj_c* other)
{
    int slot, other_slot, column_distance, row_distance;
    if (other->m_face == m_face) {
        other_slot = other->m_slot;
        slot = m_slot;
        column_distance = slot % MCARLO_BOARD_COLS - other_slot % MCARLO_BOARD_COLS;
        row_distance = slot / MCARLO_BOARD_COLS - other_slot / MCARLO_BOARD_COLS;
        if (column_distance < 0)
            column_distance = -column_distance;
        if (column_distance < MCARLO_ADJACENT) {
            if (row_distance < 0)
                row_distance = -row_distance;
            if (row_distance < MCARLO_ADJACENT)
                return 1;
        }
    }
    return 0;
}

int dMgMCarloCardObj_c::hit_test(void)
{
    u8 touch_slot;
    int touching;
    int touch_x_offset, touch_y_offset;

    if (s_m_carlo_pick_allowed == 0)
        return 0;
    if (dScMgMCarlo_c::board_busy() == 0) {
        touching = 0;
        touch_slot = g_active_player_slot;
        if (g_touch_info[touch_slot].held) {
            if (g_touch_info[touch_slot].edge)
                touching = 1;
        }
        if (touching != 0) {
            touch_x_offset = g_touch_info[touch_slot].x - (m_pos.x >> 12);
            touch_y_offset = g_touch_info[touch_slot].y - (m_pos.y >> 12);
            if (touch_x_offset > MCARLO_TOUCH_X_MIN && touch_x_offset < MCARLO_TOUCH_X_END
                && touch_y_offset > 0 && touch_y_offset < MCARLO_TOUCH_Y_END)
                return 1;
        }
    }
    return 0;
}

void dMgMCarloCardObj_c::refresh_frame(int slot)
{
    switch (m_state) {
        case CARD_WAITING:
            m_deal_delay -= 1;
            if (m_deal_delay != 0)
                return;
            s_m_carlo_deck_size--;
            deal_in(slot);
            return;

        case CARD_IDLE:
            if (m_slot != slot) {
                deal_in(slot);
                return;
            }
            if (hit_test() == 0)
                return;
            if (s_m_carlo_first_pick == 0) {
                s_m_carlo_first_pick = this;
                m_state = CARD_SELECTED;
                Audio::play_bank2_2_d(NCS_SE_MGM_C_TOUCH);
                return;
            }
            if (is_pair_with(s_m_carlo_first_pick) != 0) {
                s_m_carlo_second_pick = this;
                s_m_carlo_board_delay[0] = MCARLO_PAIR_DELAY_FRAMES;
                m_state = CARD_SELECTED;
                Audio::play_bank2_2_d(NCS_SE_MGM_C_SOROU);
                if (s_mg_coins_bet_placed == 0)
                    s_mg_coins_bet_placed = 1;
                return;
            }
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            {
                dMgMCarloCardObj_c* first = s_m_carlo_first_pick;
                first->m_state = CARD_IDLE;
            }
            s_m_carlo_first_pick = 0;
            return;

        case CARD_SELECTED:
            if (hit_test() == 0)
                return;
            m_state = CARD_IDLE;
            if (s_m_carlo_first_pick != this)
                return;
            if (s_m_carlo_second_pick != 0)
                return;
            Audio::play_bank2_2_d(NCS_SE_MGM_C_CANCEL);
            s_m_carlo_first_pick = 0;
            return;

        case CARD_ENTERING:
        case CARD_MOVING:
            approach_linear(m_pos.x, m_target.x, m_step.x);
            approach_linear(m_pos.y, m_target.y, m_step.y);
            approach_linear(m_lift, FX32_CONST(4), FX32_CONST(0.1875));
            if (m_pos.distance_to(&m_target) != 0)
                return;
            if (m_lift != FX32_CONST(4))
                return;
            m_state = CARD_IDLE;
            approach_linear(s_m_carlo_cards_moving, 0, 1);
            m_step.x = 0;
            m_step.y = 0;
            return;

        case CARD_LEAVING:
            if (approach_linear2(m_deal_delay, 0, 1) == 0)
                return;
            approach_linear(m_pos.x, -FX32_CONST(48), FX32_CONST(16));
            return;

        default:
            break;
    }
}

void dMgMCarloCardObj_c::render(void)
{
    unsigned char state;
    if (m_visible == 0)
        return;
    state = m_state;
    if (state == CARD_WAITING)
        return;
    if (state == CARD_SELECTED) {
        if ((g_global_timer & MCARLO_BLINK_BIT) != 0)
            return;
    }
    {
        int frame_index = (m_face + 1) * MCARLO_FLIP_FRAMES + (m_lift >> 12);
        unsigned short sprite = s_m_carlo_card_frame_sprites[frame_index];
        hud_render_sprite(
                s_m_carlo_card_sprites[sprite],
                (m_pos.x >> 12) + MCARLO_SPRITE_CENTER,
                (m_pos.y >> 12) + MCARLO_SPRITE_CENTER,
                -1,
                -1
        );
    }
}

void dScMgMCarlo_c::setup_board(dMgMCarloCardObj_c* cards)
{
    int stars;
    dScMgBase_c* active;
    short face_test;
    short card_index;
    short slot;
    dMgMCarloCardObj_c* card;
    dMgMCarloCardObj_c* previous;
    dMgMCarloCardObj_c* link_tail;
    dMgMCarloCardObj_c* saved_next;

    active = g_mg_scene;
    stars = (active != 0) ? active->m_hud_score : 0;

    if (stars < MCARLO_MEDIUM_STARS) {
        s_m_carlo_cols = 6;
        s_m_carlo_rows = 6;
        s_m_carlo_payout = 5;
    } else if (stars < MCARLO_HARD_STARS) {
        s_m_carlo_cols = 8;
        s_m_carlo_rows = 7;
        s_m_carlo_payout = 8;
    } else {
        s_m_carlo_cols = 10;
        s_m_carlo_rows = 8;
        s_m_carlo_payout = 10;
    }

    s_m_carlo_deck_size = s_m_carlo_rows * s_m_carlo_cols;
    s_m_carlo_card_total = s_m_carlo_rows * s_m_carlo_cols;

    do {
        for (face_test = 0; face_test < MCARLO_NUM_FACES; face_test++) {
            if (face_test < s_m_carlo_rows)
                s_m_carlo_face_counts[face_test] = s_m_carlo_cols;
            else
                s_m_carlo_face_counts[face_test] = 0;
        }

        card_index = 0;
        card = cards;
        for (; card_index < MCARLO_DECK_CARDS; card_index++) {
            card->init(card_index);
            if (card_index < s_m_carlo_card_total) {
                card->m_face = (unsigned char)dScMgMCarlo_c::draw_card_value();
            }
            card++;
        }

        slot = 0;
        s_m_carlo_first_pick = 0;
        s_m_carlo_second_pick = 0;
        s_m_carlo_board_delay[0] = 0;
        s_m_carlo_cards_moving = 0;
        s_m_carlo_deal_progress = 0;
        s_m_carlo_cards = cards;

        if (s_m_carlo_card_total - 1 > 0) {
            previous = cards;
            do {
                link_tail = &cards[slot + 1];
                saved_next = previous->m_next;
                previous->m_next = link_tail;
                link_tail->m_prev = previous;
                while (link_tail->m_next != 0) {
                    link_tail = link_tail->m_next;
                }
                link_tail->m_next = saved_next;
                previous++;
                slot++;
            } while (slot < s_m_carlo_card_total - 1);
        }
    } while (dScMgMCarlo_c::has_removable_pair() == 0);
}

int dScMgMCarlo_c::has_removable_pair(void)
{
    dMgMCarloCardObj_c *first, *second;
    first = s_m_carlo_cards;
    while (first != 0 && first->m_slot < MCARLO_BOARD_CARDS) {
        second = first->m_next;
        while (second != 0 && second->m_slot < MCARLO_BOARD_CARDS) {
            if (first->is_pair_with(second) != 0)
                return 1;
            second = second->m_next;
        }
        first = first->m_next;
    }
    return 0;
}

int dScMgMCarlo_c::board_busy(void)
{
    int busy = 1;
    short target;
    short shown;
    shown = (short)(s_m_carlo_deal_progress >> 12);
    target = (short)s_m_carlo_card_total;
    if (target > MCARLO_BOARD_CARDS)
        target = MCARLO_BOARD_CARDS;
    if (shown == target) {
        if (s_m_carlo_cards_moving == 0) {
            if (s_m_carlo_first_pick == 0 || s_m_carlo_second_pick == 0)
                busy = 0;
        }
    }
    return busy;
}

int dScMgMCarlo_c::board_ready(void)
{
    int ready = 0;
    short target;
    short shown;
    shown = (short)(s_m_carlo_deal_progress >> 12);
    target = (short)s_m_carlo_card_total;
    if (target > MCARLO_BOARD_CARDS)
        target = MCARLO_BOARD_CARDS;
    if (shown == target) {
        if (s_m_carlo_cards_moving == 0) {
            if (s_m_carlo_first_pick == 0 || s_m_carlo_second_pick == 0)
                ready = 1;
        }
    }
    return ready;
}

int dScMgMCarlo_c::draw_card_value(void)
{
    unsigned char drawn_face = 0;
    int total = 0;
    int face_test;
    for (face_test = 0; face_test < MCARLO_NUM_FACES; face_test++)
        total += s_m_carlo_face_counts[face_test];
    total = RAND_FX_SCALE(total);
    for (face_test = 0; face_test < MCARLO_NUM_FACES; face_test++) {
        total -= s_m_carlo_face_counts[face_test];
        if (total < 0) {
            drawn_face = (unsigned char)face_test;
            s_m_carlo_face_counts[face_test]--;
            break;
        }
    }
    return drawn_face;
}

void dScMgMCarlo_c::flip_dealt_cards(void)
{
    dMgMCarloCardObj_c* node = s_m_carlo_cards;
    short slot = 0;
    if ((s_m_carlo_deal_progress >> 12) <= 0)
        return;
    do {
        if (node == 0)
            return;
        node->flip_away(slot);
        slot = slot + 1;
        node = node->m_next;
    } while (slot < (s_m_carlo_deal_progress >> 12));
}

void dScMgMCarlo_c::update_board(void)
{
    dMgMCarloCardObj_c* head = s_m_carlo_cards;
    dMgMCarloCardObj_c* card;
    short slot;

    if (s_m_carlo_first_pick != 0) {
        if (s_m_carlo_second_pick != 0) {
            if (--s_m_carlo_board_delay[0] == 0) {
                if (s_m_carlo_first_pick->m_slot > s_m_carlo_second_pick->m_slot)
                    s_m_carlo_deal_progress = s_m_carlo_second_pick->m_slot << 12;
                else
                    s_m_carlo_deal_progress = s_m_carlo_first_pick->m_slot << 12;

                {
                    dMgMCarloCardObj_c* first = s_m_carlo_first_pick;
                    if (s_m_carlo_cards == first)
                        s_m_carlo_cards = first->m_next;
                    if (s_m_carlo_cards_tail == first)
                        s_m_carlo_cards_tail = first->m_prev;
                    if (first->m_prev != 0)
                        first->m_prev->m_next = first->m_next;
                    if (first->m_next != 0)
                        first->m_next->m_prev = first->m_prev;
                    first->m_next = 0;
                    first->m_prev = first->m_next;
                }
                {
                    dMgMCarloCardObj_c* second = s_m_carlo_second_pick;
                    if (s_m_carlo_cards == second)
                        s_m_carlo_cards = second->m_next;
                    if (s_m_carlo_cards_tail == second)
                        s_m_carlo_cards_tail = second->m_prev;
                    if (second->m_prev != 0)
                        second->m_prev->m_next = second->m_next;
                    if (second->m_next != 0)
                        second->m_next->m_prev = second->m_prev;
                    second->m_next = 0;
                    second->m_prev = second->m_next;
                }

                s_m_carlo_second_pick = 0;
                s_m_carlo_first_pick = 0;
                approach_linear(s_m_carlo_card_total, 0, 2);
            }
            card = head;
            for (slot = 0; slot < (s_m_carlo_deal_progress >> 12); slot++) {
                if (card == 0)
                    return;
                if (card->m_state == CARD_ENTERING)
                    card->refresh_frame(slot);
                card = card->m_next;
            }
            return;
        }
    }

    {
        int target = (short)s_m_carlo_card_total;
        if (target > MCARLO_BOARD_CARDS)
            target = MCARLO_BOARD_CARDS;
        approach_linear(s_m_carlo_deal_progress, target << 12, FX32_CONST(0.5));
    }
    card = head;
    for (slot = 0; slot < (s_m_carlo_deal_progress >> 12); slot++) {
        if (card == 0)
            return;
        card->refresh_frame(slot);
        card = card->m_next;
    }
}

dMgMCarloCardObj_c::~dMgMCarloCardObj_c()
{ }

OamEntry* s_m_carlo_card_sprites[19] = {
    s_mg_card_sprites[0],  s_mg_card_sprites[1],  s_mg_card_sprites[2],  s_mg_card_sprites[11],
    s_mg_card_sprites[12], s_mg_card_sprites[13], s_mg_card_sprites[14], s_mg_card_sprites[3],
    s_mg_card_sprites[4],  s_mg_card_sprites[5],  s_mg_card_sprites[6],  s_mg_card_sprites[9],
    s_mg_card_sprites[10], s_mg_card_sprites[7],  s_mg_card_sprites[8],  s_mg_card_sprites[15],
    s_mg_card_sprites[16], s_mg_card_sprites[17], s_mg_card_sprites[18],
};

short s_m_carlo2_board_delay[0x28];
