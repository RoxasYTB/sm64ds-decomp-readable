#define MCARLO2_BOARD_COLS   5
#define MCARLO2_BOARD_CARDS  20
#define MCARLO2_DECK_CARDS   40
#define MCARLO2_CARD_STEP_X  32
#define MCARLO2_BOARD_LEFT   0x30
#define MCARLO2_ROW_STEP_Y   0x30
#define MCARLO2_BOARD_ROWS   4
#define MCARLO2_NUM_FACES    10
#define MCARLO2_LAST_BOARD_STEP 9
#define MC2_ROUND_INITIAL_DEAL 2
#define MC2_ROUND_PLAY        3
#define MC2_ROUND_WAIT_DEALER 4
#define MC2_ROUND_WAIT_TOUCH  5
#define MC2_ROUND_FLIPPED     6
#define MCARLO2_TOP_SCREEN_Y_OFFSET 0x20
#define MCARLO2_OBJ_PLTT_BYTES 0x100
#define MCARLO2_START_STOCK  10
#define MCARLO2_HALF_SECOND_FRAMES 30
#define MCARLO2_REVEAL_FROM  10
#define MCARLO2_REVEAL_COUNT 2
#define MCARLO2_REVEAL_TO    18
#define MCARLO2_DECK_X       232
#define MCARLO2_DECK_NUMBER_Y 0x28
#define MCARLO2_DECK_ICON_Y  24
#define MCARLO2_BLINK_X      0xe0
#define MCARLO2_BLINK_Y      0xa0
#define MCARLO2_DECK_PILE_X  0x70
#define MCARLO2_DEAL_SPEED   0x124
#define MCARLO2_ADJACENT     2
#define MCARLO2_TOUCH_X_MIN  7
#define MCARLO2_TOUCH_X_END  0x28
#define MCARLO2_TOUCH_Y_END  0x31
#define MCARLO2_PAIR_DELAY_FRAMES 32
#define MCARLO2_BLINK_BIT    8
#define MCARLO2_FLIP_FRAMES  5
#define MCARLO2_SPRITE_CENTER 0x18

#include "minigame/pair_a_gone.h"
#include "nitro/hw/io_registers.h"
#include "minigame/picture_poker.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/calc.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"

#define MC2_CARD_WAITING 0
#define MC2_CARD_DEALING 1
#define MC2_CARD_IDLE    2
#define MC2_CARD_PICKED  3
#define MC2_CARD_SLIDING 4
#define MC2_CARD_LEAVING 5
#define MC2_BOARD_SLOTS  0x14
#define MC2_LAST_SLOT    0x13

#define ASSET_D_2D_MG_CARD_NCL_BIN 0x00bb

extern "C" void render_oam_main_screen(OamEntry* oam, int, int, int, int);
extern "C" void hud_render_sprite(OamEntry* attr, int, int, int, int);
extern "C" void mg_commit_records(void);
extern "C" s32 get_game_language(void);

extern dMgMCarlo2CardObj_c* s_m_carlo2_card_tail;

extern dMgMCarlo2CardObj_c* s_m_carlo2_card_head;

extern dMgMCarlo2CardObj_c* s_m_carlo2_first_pick;

extern dMgMCarlo2CardObj_c* s_m_carlo2_second_pick;

extern dMgMCarlo2CardObj_c* s_m_carlo2_cards_tail;

extern dMgMCarlo2CardObj_c* s_m_carlo2_cards;

extern s16 s_m_carlo2_board_delay[];
extern s16 s_m_carlo2_cards_moving;
extern s16 s_m_carlo2_board_step;
extern int s_m_carlo2_face_counts[];
extern OamEntry* s_mg_card_sprites[];

extern OamEntry* s_m_carlo2_card_sprites[23];

extern unsigned short s_m_carlo2_card_frame_sprites[];

extern "C" {
extern const int s_m_carlo2_start_face_counts[10] = { 8, 8, 8, 8, 8, 0, 0, 0, 0, 0 };

extern const int s_m_carlo2_board_rows[10][10] = {
    { 4, 4, 4, 4, 4, 0, 0, 0, 0, 0 }, { 2, 2, 4, 4, 4, 4, 0, 0, 0, 0 }, { 2, 2, 2, 2, 4, 4, 4, 0, 0, 0 },
    { 2, 2, 2, 2, 2, 2, 4, 4, 0, 0 }, { 0, 4, 2, 2, 2, 2, 2, 2, 4, 0 }, { 2, 0, 4, 2, 2, 2, 2, 2, 2, 2 },
    { 2, 2, 0, 4, 2, 2, 2, 2, 2, 2 }, { 2, 2, 2, 0, 4, 2, 2, 2, 2, 2 }, { 2, 2, 2, 2, 0, 4, 2, 2, 2, 2 },
    { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 },
};

int s_m_carlo2_card_ncg_by_language[5] = { 186, 188, 183, 184, 185 };
}

extern int g_global_timer;

extern unsigned char g_sub_screen_layers;

extern unsigned char g_main_screen_layers;
extern "C" {
void* load_file(int handle);

void decompress_lz16(void* src, void* dst);
}

void load_card2_sub_bg3(void*);
void dealer_start_shuffle(CardDealer* dealer, int unused, short count, s16* counter);
int dealer_is_idle(CardDealer* dealer);
extern "C" {
void dealer_draw(void* t);
}
extern "C" {
int dealer_load(void* t);
}

dMgMCarlo2CardObj_c::dMgMCarlo2CardObj_c()
    : m_prev(0)
    , m_next(0)
{ }

void* d_sc_mg_m_carlo2_c_class_init()
{
    return new dScMgMCarlo2_c;
}

s32 dScMgMCarlo2_c::init_resources()
{
    int lang;
    void *tiles, *palette;
    mg_set_top_screen_y_offset(MCARLO2_TOP_SCREEN_Y_OFFSET);
    load_card2_sub_bg3(this);
    lang = get_game_language();
    tiles = load_file(s_m_carlo2_card_ncg_by_language[lang]);
    palette = load_file(ASSET_D_2D_MG_CARD_NCL_BIN);
    decompress_lz16(tiles, G2_GetOBJCharPtr());
    decompress_lz16(tiles, G2S_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MCARLO2_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(palette, 0, MCARLO2_OBJ_PLTT_BYTES);
    deallocate(tiles);
    deallocate(palette);
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);
    G2S_SetBG1Priority(0);
    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;
    mg_place_banners_on_top_screen();
    start_round(-1);
    this->m_timer = 0;
    this->m_credits = MCARLO2_START_STOCK;
    this->m_credits_shown = this->m_credits;
    return 1;
}

void dScMgMCarlo2_c::start_round(int)
{
    dScMgMCarlo2_c::setup_board(m_array);
    s_m_carlo2_pick_allowed = 0;
    m_deal_count = 0;
    m_dealer.m_reserved = 1;
    m_dealer.start_shuffle(4, 4, &m_deal_count);
    m_dealer.m_hand = 1;
    m_timer = 0;
    mg_submit_score(0);
    m_round_state = 1;
}

int dScMgMCarlo2_c::can_end_state(int)
{
    short state = m_round_state;
    switch (state) {
        case MC2_ROUND_WAIT_DEALER:
            if (m_dealer.is_idle() != 0) {
                m_round_state++;
            }
            break;
        case MC2_ROUND_WAIT_TOUCH: {
            unsigned char idx = g_active_player_slot;

            int found = 0;
            if (g_touch_info[idx].held != 0) {
                found = g_touch_info[idx].edge != 0;
            }
            if (found != 0) {
                short* p;
                sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
                m_timer = MCARLO2_HALF_SECOND_FRAMES;
                dScMgMCarlo2_c::flip_dealt_cards();
                p = &m_round_state;
                *p += 1;
            }
            break;
        }
        case MC2_ROUND_FLIPPED:
        default:
            if (approach_linear2(m_timer, 0, 1) != 0) {
                return 1;
            }
            break;
    }
    return 0;
}

static inline int has_selected_pair()
{
    return s_m_carlo2_first_pick != 0 && s_m_carlo2_second_pick != 0;
}

s32 dScMgMCarlo2_c::behavior()
{
    switch (m_round_state) {
        case 1:
            m_round_state++;
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
        case MC2_ROUND_INITIAL_DEAL:
            s_m_carlo2_deal_progress = m_deal_count * MCARLO2_BOARD_COLS << 12;
            if (m_deal_count == MCARLO2_BOARD_ROWS) {
                if (dScMgMCarlo2_c::board_busy() == 0) {
                    m_deal_count = 0;
                    m_round_state++;
                }
            }
            break;
        case MC2_ROUND_PLAY:
            if (dScMgMCarlo2_c::board_ready() == 0) {
                int dealt;
                if (s_m_carlo2_pick_allowed == 1)
                    s_m_carlo2_pick_allowed = 0;
                dealt = s_m_carlo2_deal_progress >> 12;
                if (s_m_carlo2_deck_size != 0 && dealt > MCARLO2_REVEAL_FROM && dealt <= MCARLO2_REVEAL_TO
                    && m_dealer.is_idle() != 0) {
                    m_deal_count = 0;
                    m_dealer.m_reserved = 0;
                    m_dealer.start_reveal(MCARLO2_REVEAL_COUNT, &m_deal_count);
                    if (s_m_carlo2_deck_size == MCARLO2_REVEAL_COUNT)
                        m_dealer.m_hand = 0;
                } else {
                    int lim = m_deal_count + MCARLO2_REVEAL_TO;
                    if (dealt >= lim) {
                        if (!has_selected_pair())
                            s_m_carlo2_deal_progress = lim << 12;
                    }
                }
            } else {
                if (s_m_carlo2_pick_allowed == 0) {
                    if (dScMgMCarlo2_c::has_removable_pair() != 0) {
                        s_m_carlo2_pick_allowed = 1;
                    } else {
                        if (s_m_carlo2_cards_wanted != 0) {
                            if (m_dealer.m_hand == 1) {
                                m_dealer.m_hand = 0;
                            } else if (m_dealer.is_idle_at_rest() != 0) {
                                m_dealer.play_lose();
                                mg_set_shared_state(MG_STATE_GAME_OVER);
                                m_prompt_enabled = 0;
                                m_round_state++;
                            }
                        }
                        s_m_carlo2_pick_allowed = 0;
                    }
                }
            }
            break;
    }

    m_dealer.refresh_frame();
    dScMgMCarlo2_c::update_board();
    return 1;
}

s32 dScMgMCarlo2_c::render()
{
    short score;
    dMgMCarlo2CardObj_c* lifted;
    int i;
    int j;
    dMgMCarlo2CardObj_c* flat;

    camera_init_dealer_view(&m_camera);

    score = s_m_carlo2_score;
    if (score > MG_COUNTER_MAX)
        score = MG_COUNTER_MAX;
    mg_draw_number(MCARLO2_DECK_X, MCARLO2_DECK_NUMBER_Y, score, 1, -1, 0, 0);

    render_oam_main_screen(s_m_carlo_hud_sprite, MCARLO2_DECK_X, MCARLO2_DECK_ICON_Y, -1, -1);

    if (this->m_round_state == MC2_ROUND_WAIT_TOUCH)
        draw_blink_sprite(MCARLO2_BLINK_X, MCARLO2_BLINK_Y);

    lifted = s_m_carlo2_cards_tail;
    for (i = 0; i < MCARLO2_BOARD_CARDS; i++) {
        if (lifted == 0)
            break;
        if (lifted->m_step.y > 0)
            lifted->render();
        lifted = lifted->m_prev;
    }

    flat = s_m_carlo2_cards_tail;
    for (j = 0; j < MCARLO2_BOARD_CARDS; j++) {
        if (flat == 0)
            break;
        if (flat->m_step.y == 0)
            flat->render();
        flat = flat->m_prev;
    }

    m_dealer.draw_self();
    return 1;
}

s32 dScMgMCarlo2_c::cleanup_resources()
{
    mg_commit_records();
    return 1;
}

void dMgMCarlo2CardObj_c::init(int slot)
{
    m_slot = slot;
    if (slot >= MC2_BOARD_SLOTS) {
        m_deal_delay = 1;
    } else {
        m_deal_delay = (((slot % MCARLO2_BOARD_COLS) << 1) + 1);
    }
    m_lift = 0;
    if (slot == MC2_LAST_SLOT)
        s_m_carlo2_cards_tail = this;
    m_visible = 1;
    m_step.x = 0;
    m_step.y = 0;
    m_state = MC2_CARD_WAITING;
    m_face = dScMgMCarlo2_c::draw_card_value();
    m_next = 0;
    m_prev = m_next;
}

void dMgMCarlo2CardObj_c::deal_in(int slot)
{
    FxVec2 delta;

    if (slot >= MC2_BOARD_SLOTS)
        return;

    if (m_slot >= MC2_BOARD_SLOTS) {
        m_pos.x = (MCARLO2_DECK_PILE_X - ((s_m_carlo2_deck_size >> 2) << 1)) << 12;
        m_pos.y = -FX32_CONST(48);
        s_m_carlo2_cards_tail = this;
        m_state = MC2_CARD_DEALING;
    } else if (m_state == MC2_CARD_WAITING) {
        m_pos.x = (MCARLO2_DECK_PILE_X - ((s_m_carlo2_deck_size >> 2) << 1)) << 12;
        m_pos.y = -FX32_CONST(48);
        m_state = MC2_CARD_SLIDING;
        s_m_carlo2_cards_moving++;
    } else {
        m_state = MC2_CARD_SLIDING;
        s_m_carlo2_cards_moving++;
    }

    m_target.x = ((slot % MCARLO2_BOARD_COLS) * MCARLO2_CARD_STEP_X + MCARLO2_BOARD_LEFT) << 12;
    m_target.y = ((slot / MCARLO2_BOARD_COLS) * MCARLO2_ROW_STEP_Y) << 12;
    m_slot = slot;

    delta.set_diff(&m_target, &m_pos);

    m_step = delta;
    m_step.scale_by(MCARLO2_DEAL_SPEED);

    if (m_step.x < 0)
        m_step.x = -m_step.x;
    if (m_step.y < 0)
        m_step.y = -m_step.y;
}

void dMgMCarlo2CardObj_c::flip_away(int order)
{
    m_deal_delay = ((MCARLO2_BOARD_COLS - 1 - order % MCARLO2_BOARD_COLS) * 2);
    m_state = MC2_CARD_LEAVING;
}

int dMgMCarlo2CardObj_c::is_pair_with(dMgMCarlo2CardObj_c* other)
{
    int mine, theirs, dx, dy;
    if (other->m_face == m_face) {
        theirs = other->m_slot;
        mine = m_slot;
        dx = mine % MCARLO2_BOARD_COLS - theirs % MCARLO2_BOARD_COLS;
        dy = mine / MCARLO2_BOARD_COLS - theirs / MCARLO2_BOARD_COLS;
        if (dx < 0)
            dx = -dx;
        if (dx < MCARLO2_ADJACENT) {
            if (dy < 0)
                dy = -dy;
            if (dy < MCARLO2_ADJACENT)
                return 1;
        }
    }
    return 0;
}

int dMgMCarlo2CardObj_c::hit_test()
{
    u8 idx;
    int touching;
    int dx, dy;

    if (s_m_carlo2_pick_allowed == 0)
        return 0;
    if (dScMgMCarlo2_c::board_busy() == 0) {
        touching = 0;
        idx = g_active_player_slot;
        if (g_touch_info[idx].held) {
            if (g_touch_info[idx].edge)
                touching = 1;
        }
        if (touching != 0) {
            dx = g_touch_info[idx].x - (m_pos.x >> 12);
            dy = g_touch_info[idx].y - (m_pos.y >> 12);
            if (dx > MCARLO2_TOUCH_X_MIN && dx < MCARLO2_TOUCH_X_END && dy > 0 && dy < MCARLO2_TOUCH_Y_END)
                return 1;
        }
    }
    return 0;
}

void dMgMCarlo2CardObj_c::refresh_frame(int slot)
{
    switch (m_state) {
        case MC2_CARD_WAITING:
            m_deal_delay--;
            if (m_deal_delay != 0)
                return;
            s_m_carlo2_deck_size--;
            deal_in(slot);
            return;
        case MC2_CARD_IDLE:
            if (m_slot != slot) {
                deal_in(slot);
                return;
            }
            if (hit_test() == 0)
                return;
            if (s_m_carlo2_first_pick == 0) {
                s_m_carlo2_first_pick = this;
                m_state = MC2_CARD_PICKED;
                Audio::play_bank2_2_d(NCS_SE_MGM_C_TOUCH);
                return;
            }
            if (is_pair_with(s_m_carlo2_first_pick) != 0) {
                s_m_carlo2_second_pick = this;
                s_m_carlo2_board_delay[0] = MCARLO2_PAIR_DELAY_FRAMES;
                m_state = MC2_CARD_PICKED;
                Audio::play_bank2_2_d(NCS_SE_MGM_C_SOROU);
                return;
            }
            s_m_carlo2_first_pick->m_state = MC2_CARD_IDLE;
            s_m_carlo2_first_pick = 0;
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            return;
        case MC2_CARD_PICKED:
            if (hit_test() == 0)
                return;
            m_state = MC2_CARD_IDLE;
            if (s_m_carlo2_first_pick != this)
                return;
            if (s_m_carlo2_second_pick != 0)
                return;
            Audio::play_bank2_2_d(NCS_SE_MGM_C_CANCEL);
            s_m_carlo2_first_pick = 0;
            return;
        case MC2_CARD_DEALING:
        case MC2_CARD_SLIDING:
            approach_linear(m_pos.x, m_target.x, m_step.x);
            approach_linear(m_pos.y, m_target.y, m_step.y);
            approach_linear(m_lift, FX32_CONST(4), FX32_CONST(0.1875));
            if (m_pos.distance_to(&m_target) != 0)
                return;
            if (m_lift != FX32_CONST(4))
                return;
            m_state = MC2_CARD_IDLE;
            approach_linear2(s_m_carlo2_cards_moving, 0, 1);
            m_step.x = 0;
            m_step.y = 0;
            return;
        case MC2_CARD_LEAVING:
            if (approach_linear2(m_deal_delay, 0, 1) == 0)
                return;
            approach_linear(m_pos.x, -FX32_CONST(48), FX32_CONST(16));
    }
}

void dMgMCarlo2CardObj_c::render()
{
    unsigned char state;
    if (m_visible == 0)
        return;
    state = m_state;
    if (state == MC2_CARD_WAITING)
        return;
    if (state == MC2_CARD_PICKED) {
        if ((g_global_timer & MCARLO2_BLINK_BIT) != 0)
            return;
    }
    {
        int idx = (m_face + 1) * MCARLO2_FLIP_FRAMES + (m_lift >> 12);
        unsigned short sprite = s_m_carlo2_card_frame_sprites[idx];
        hud_render_sprite(
                s_m_carlo2_card_sprites[sprite],
                (m_pos.x >> 12) + MCARLO2_SPRITE_CENTER,
                (m_pos.y >> 12) + MCARLO2_SPRITE_CENTER,
                -1,
                -1
        );
    }
}

void dScMgMCarlo2_c::setup_board(dMgMCarlo2CardObj_c* base)
{
    do {
        {
            s16 i = 0;
            do {
                s_m_carlo2_face_counts[i] = s_m_carlo2_start_face_counts[i];
                i = i + 1;
            } while (i < MCARLO2_NUM_FACES);
        }
        {
            s16 j = 0;
            dMgMCarlo2CardObj_c* p = base;
            do {
                p->init(j);
                p = p + 1;
                j = j + 1;
            } while (j < MCARLO2_DECK_CARDS);
        }
        s_m_carlo2_card_tail = 0;
        s_m_carlo2_cards = base;
        s_m_carlo2_card_head = 0;
        s_m_carlo2_first_pick = 0;
        s_m_carlo2_second_pick = 0;
        s_m_carlo2_board_delay[0] = 0;
        s_m_carlo2_cards_moving = 0;
        s_m_carlo2_cards_wanted = MCARLO2_DECK_CARDS;
        s_m_carlo2_deck_size = MCARLO2_DECK_CARDS;
        s_m_carlo2_board_step = 0;
        s_m_carlo2_score = 0;
        s_m_carlo2_deal_progress = 0;
        {
            s16 i = 0;
            dMgMCarlo2CardObj_c* h = base;
            do {
                dMgMCarlo2CardObj_c* t = &base[i + 1];
                dMgMCarlo2CardObj_c* save = h->m_next;
                h->m_next = t;
                t->m_prev = h;
                {
                    dMgMCarlo2CardObj_c* u = t->m_next;
                    if (u != 0) {
                        do {
                            t = u;
                            u = u->m_next;
                        } while (u != 0);
                    }
                }
                t->m_next = save;
                if (t->m_next == 0)
                    s_m_carlo2_card_tail = t;
                h = h + 1;
                i++;
            } while (i < MCARLO2_DECK_CARDS - 1);
        }
    } while (has_removable_pair() == 0);
}

int dScMgMCarlo2_c::has_removable_pair()
{
    dMgMCarlo2CardObj_c *p, *q;
    p = s_m_carlo2_cards;
    while (p != 0 && p->m_slot < MCARLO2_BOARD_CARDS) {
        q = p->m_next;
        while (q != 0 && q->m_slot < MCARLO2_BOARD_CARDS) {
            if (p->is_pair_with(q) != 0)
                return 1;
            q = q->m_next;
        }
        p = p->m_next;
    }
    return 0;
}

int dScMgMCarlo2_c::board_busy()
{
    int ret = 1;
    int dealt = (s_m_carlo2_deal_progress << 4) >> 0x10;
    int wanted = s_m_carlo2_cards_wanted;
    if (wanted > MC2_BOARD_SLOTS)
        wanted = MC2_BOARD_SLOTS;
    if (dealt == wanted && s_m_carlo2_cards_moving == 0) {
        if (s_m_carlo2_first_pick == 0 || s_m_carlo2_second_pick == 0) {
            ret = 0;
        }
    }
    return ret;
}

int dScMgMCarlo2_c::board_ready()
{
    int dealt = (s_m_carlo2_deal_progress << 4) >> 16;
    int ready = 0;
    int wanted = s_m_carlo2_cards_wanted;

    if (wanted > MC2_BOARD_SLOTS) {
        wanted = MC2_BOARD_SLOTS;
    }
    if (dealt == wanted && s_m_carlo2_cards_moving == 0
        && (s_m_carlo2_first_pick == 0 || s_m_carlo2_second_pick == 0)) {
        ready = 1;
    }
    return ready;
}

int dScMgMCarlo2_c::draw_card_value()
{
    unsigned char pick = 0;
    int total = 0;
    int i;
    for (i = 0; i < MCARLO2_NUM_FACES; i++)
        total += s_m_carlo2_face_counts[i];
    total = RAND_FX_SCALE(total);
    for (i = 0; i < MCARLO2_NUM_FACES; i++) {
        total -= s_m_carlo2_face_counts[i];
        if (total < 0) {
            pick = i;
            s_m_carlo2_face_counts[i]--;
            break;
        }
    }
    return pick;
}

void dScMgMCarlo2_c::flip_dealt_cards()
{
    dMgMCarlo2CardObj_c* node = s_m_carlo2_cards;
    short i = 0;
    if ((s_m_carlo2_deal_progress >> 12) <= 0)
        return;
    do {
        if (node == 0)
            return;
        node->flip_away(i);
        i = i + 1;
        node = node->m_next;
    } while (i < (s_m_carlo2_deal_progress >> 12));
}

void dScMgMCarlo2_c::update_board()
{
    dMgMCarlo2CardObj_c* head = s_m_carlo2_cards;

    if (s_m_carlo2_first_pick != 0 && s_m_carlo2_second_pick != 0) {
        s_m_carlo2_board_delay[0] -= 1;
        if (s_m_carlo2_board_delay[0] == 0) {
            dMgMCarlo2CardObj_c* first;
            dMgMCarlo2CardObj_c* second;
            dMgMCarlo2CardObj_c* tail;
            dMgMCarlo2CardObj_c* next;
            s16 second_slot = s_m_carlo2_second_pick->m_slot;
            s16 first_slot = s_m_carlo2_first_pick->m_slot;
            if (first_slot > second_slot)
                s_m_carlo2_deal_progress = second_slot << 12;
            else
                s_m_carlo2_deal_progress = first_slot << 12;

            first = s_m_carlo2_first_pick;
            if (s_m_carlo2_cards == first)
                s_m_carlo2_cards = first->m_next;
            if (s_m_carlo2_card_head == first)
                s_m_carlo2_card_head = first->m_next;
            if (s_m_carlo2_cards_tail == first)
                s_m_carlo2_cards_tail = first->m_prev;
            if (s_m_carlo2_card_tail == first)
                s_m_carlo2_card_tail = first->m_prev;
            if (first->m_prev != 0)
                first->m_prev->m_next = first->m_next;
            if (first->m_next != 0)
                first->m_next->m_prev = first->m_prev;
            first->m_next = 0;
            first->m_prev = first->m_next;

            second = s_m_carlo2_second_pick;
            if (s_m_carlo2_cards == second)
                s_m_carlo2_cards = second->m_next;
            if (s_m_carlo2_card_head == second)
                s_m_carlo2_card_head = second->m_next;
            if (s_m_carlo2_cards_tail == second)
                s_m_carlo2_cards_tail = second->m_prev;
            if (s_m_carlo2_card_tail == second)
                s_m_carlo2_card_tail = second->m_prev;
            if (second->m_prev != 0)
                second->m_prev->m_next = second->m_next;
            if (second->m_next != 0)
                second->m_next->m_prev = second->m_prev;
            second->m_next = 0;
            second->m_prev = second->m_next;

            first = s_m_carlo2_first_pick;
            tail = s_m_carlo2_card_head;
            if (tail == 0) {
                s_m_carlo2_card_head = first;
            } else {
                next = tail->m_next;
                if (next != 0) {
                    do {
                        tail = next;
                        next = next->m_next;
                    } while (next != 0);
                }
                tail->m_next = first;
                first->m_prev = tail;
                first->m_next = 0;
            }

            second = s_m_carlo2_second_pick;
            tail = s_m_carlo2_card_head;
            if (tail == 0) {
                s_m_carlo2_card_head = second;
            } else {
                next = tail->m_next;
                if (next != 0) {
                    do {
                        tail = next;
                        next = next->m_next;
                    } while (next != 0);
                }
                tail->m_next = second;
                second->m_prev = tail;
                second->m_next = 0;
            }

            s_m_carlo2_second_pick = 0;
            s_m_carlo2_first_pick = 0;
            approach_linear2(s_m_carlo2_score, MG_COUNTER_MAX, 2);
            approach_linear2(s_m_carlo2_cards_wanted, 0, 2);
            mg_submit_score(s_m_carlo2_score);

            if (s_m_carlo2_cards_wanted <= MC2_BOARD_SLOTS) {
                {
                    int i = 0;
                    s16 idx = s_m_carlo2_board_step;
                    do {
                        s_m_carlo2_face_counts[i] += s_m_carlo2_board_rows[idx][i];
                        i += 1;
                    } while (i < MCARLO2_NUM_FACES);
                }
                {
                    dMgMCarlo2CardObj_c* p = s_m_carlo2_card_head;
                    if (p != 0) {
                        do {
                            dMgMCarlo2CardObj_c* nxt = p->m_next;
                            if (s_m_carlo2_cards == p)
                                s_m_carlo2_cards = nxt;
                            if (s_m_carlo2_card_head == p)
                                s_m_carlo2_card_head = p->m_next;
                            if (s_m_carlo2_cards_tail == p)
                                s_m_carlo2_cards_tail = p->m_prev;
                            if (s_m_carlo2_card_tail == p)
                                s_m_carlo2_card_tail = p->m_prev;
                            if (p->m_prev != 0)
                                p->m_prev->m_next = p->m_next;
                            if (p->m_next != 0)
                                p->m_next->m_prev = p->m_prev;
                            p->m_next = 0;
                            p->m_prev = p->m_next;
                            p->init((s16)(s_m_carlo2_card_tail->m_slot + 1));
                            {
                                dMgMCarlo2CardObj_c* h = s_m_carlo2_card_tail;
                                dMgMCarlo2CardObj_c* save = h->m_next;
                                h->m_next = p;
                                p->m_prev = h;

                                dMgMCarlo2CardObj_c* last;
                                for (last = p; last->m_next != 0; last = last->m_next) {
                                }
                                last->m_next = save;
                                if (last->m_next == 0)
                                    s_m_carlo2_card_tail = last;
                            }
                            p = nxt;
                        } while (p != 0);
                    }
                }
                approach_linear2(s_m_carlo2_board_step, MCARLO2_LAST_BOARD_STEP, 1);
                s_m_carlo2_deck_size += MC2_BOARD_SLOTS;
                s_m_carlo2_cards_wanted += MC2_BOARD_SLOTS;
            }
        }
        {
            s16 i = 0;
            if ((s_m_carlo2_deal_progress >> 12) <= 0)
                return;
            do {
                if (head == 0)
                    return;
                if (head->m_state == MC2_CARD_DEALING)
                    head->refresh_frame(i);
                i = i + 1;
                head = head->m_next;
            } while (i < (s_m_carlo2_deal_progress >> 12));
        }
    } else {
        int v = s_m_carlo2_cards_wanted;
        if (v > MC2_BOARD_SLOTS)
            v = MC2_BOARD_SLOTS;
        approach_linear(s_m_carlo2_deal_progress, v << 12, FX32_CONST(0.5));
        {
            s16 i = 0;
            if ((s_m_carlo2_deal_progress >> 12) <= 0)
                return;
            do {
                if (head == 0)
                    return;
                head->refresh_frame(i);
                i = i + 1;
                head = head->m_next;
            } while (i < (s_m_carlo2_deal_progress >> 12));
        }
    }
}

dMgMCarlo2CardObj_c::~dMgMCarlo2CardObj_c()
{ }

OamEntry* s_m_carlo2_card_sprites[23] = {
    s_mg_card_sprites[0],  s_mg_card_sprites[1],  s_mg_card_sprites[2],  s_mg_card_sprites[11],
    s_mg_card_sprites[12], s_mg_card_sprites[13], s_mg_card_sprites[14], s_mg_card_sprites[3],
    s_mg_card_sprites[4],  s_mg_card_sprites[5],  s_mg_card_sprites[6],  s_mg_card_sprites[9],
    s_mg_card_sprites[10], s_mg_card_sprites[7],  s_mg_card_sprites[8],  s_mg_card_sprites[15],
    s_mg_card_sprites[16], s_mg_card_sprites[17], s_mg_card_sprites[18], s_mg_card_sprites[19],
    s_mg_card_sprites[20], s_mg_card_sprites[21], s_mg_card_sprites[22],
};
