#define CARD_RANK_PAIR           1
#define CARD_RANK_TWO_PAIR       2
#define CARD_RANK_THREE_OF_KIND  3
#define CARD_RANK_FULL_HOUSE     4
#define CARD_RANK_FOUR_OF_KIND   5
#define CARD_RANK_FIVE_OF_KIND   6
#define CARD_BUTTON_HALF_W       0x48
#define CARD_BUTTON_HALF_H       0x14
#define CARD_ROW_FIRST_X         0x2c
#define CARD_ROW_STEP            0x28
#define CARD_PAYOUT_SPRITE_X     40
#define CARD_PAYOUT_ROW_Y        0xc
#define CARD_PAYOUT_ROW_STEP     0x10
#define CARD_PAYOUT_OVERLAY_Y    56

#include "minigame/picture_poker.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "engine/math/vector_2d.h"
#include "engine/render/sprite_attributes.h"
#include "game/player/player_controls.h"
#include "game/game_decls.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define ASSET_D_2D_MG_CARD_UP_NCG_BIN 0x00bd
#define ASSET_D_2D_MG_CARD_UP_NCL_BIN 0x00be

#define ASSET_D_2D_MG_CARD_NCL_BIN 0x00bb

#define CARD_HAND_SIZE   5
#define CARD_FACE_FRAMES 5
#define CARD_SORT_KEY_BEST -2
#define CARD_SORT_KEY_NEXT -1
#define CARD_FACE_START_WEIGHT 5
#define CARD_MULTI_SWAP_MIN 2
#define CARD_PAYOUT_ROW_BOTTOM_Y 0xb0

#define CARD_ROUND_START         1
#define CARD_ROUND_DEAL_IN       2
#define CARD_ROUND_PAUSE         3
#define CARD_ROUND_PICK          4
#define CARD_ROUND_PLAYER_DRAW   5
#define CARD_ROUND_MARK_DEALER   6
#define CARD_ROUND_DEALER_DRAW   7
#define CARD_ROUND_REVEAL        8
#define CARD_ROUND_ARRANGE       9
#define CARD_ROUND_WAIT_HOME     10
#define CARD_ROUND_LIFT          11
#define CARD_ROUND_SHOW_RANKS    12
#define CARD_ROUND_RESOLVE       13
#define CARD_END_SHOW_RESULT     0xe
#define CARD_END_PAYOUT          0xf
#define CARD_END_WAIT_COINS      0x10
#define CARD_END_CHECK_CREDITS   0x11
#define CARD_END_WAIT_FLY_OFF    0x12
#define CARD_DEAL_PAUSE_FRAMES   16
#define CARD_LIFT_DELAY_FRAMES   20
#define CARD_BANNER_X            0x80
#define CARD_DEALER_BANNER_Y     0x48
#define CARD_PLAYER_BANNER_Y     0x78
#define CARD_TOP_SCREEN_Y_OFFSET 0x20
#define CARD_BLEND_EVA           0x10
#define CARD_BLEND_EVB           8
#define CARD_OAM_MODE_MASK       0xc00
#define CARD_OAM_MODE_XLU        0x400
#define CARD_OAM_PALETTE_MASK    0xf000
#define CARD_OAM_TMPL_END        0xffff
#define CARD_BLINK_BIT           8
#define CARD_PAIR_SIZE           2
#define CARD_HIGHLIGHT_NONE      0
#define CARD_HIGHLIGHT_PLAYER    1
#define CARD_HIGHLIGHT_DEALER    2
#define CARD_HUD_BLINK_BIT       0x10
#define CARD_TOUCH_X_MIN         8
#define CARD_TOUCH_X_END         0x29
#define CARD_TOUCH_Y_END         0x31
#define CARD_HAND_BASE_Y_ROW     5
#define CARD_NUM_FACES   6
#define CARD_LAST_FACE   (CARD_NUM_FACES - 1)
#define CARD_NO_FACE     6
#define CARD_MAIN_OBJ_PLTT_BYTES 0x20
#define CARD_SUB_OBJ_PLTT_BYTES  0x100
#define CARD_SPRITE_CENTER       24
#define CARD_HALF_SECOND   30
#define CARD_ONE_SECOND    60
#define CARD_RESULT_DELAY  90
#define CARD_CREDITS_X     0xc
#define CARD_CREDITS_Y     0xc
#define CARD_TALLY_X       0xe0
#define CARD_TALLY_Y       0x14
#define CARD_HUD_X         0x80
#define CARD_HUD_Y         0x58
#define CARD_PAYOUT_X      0x14

#define CARD_IDLE     0
#define CARD_FLY_IN   1
#define CARD_IN_HAND  2
#define CARD_SELECTED 3
#define CARD_DISCARD  4
#define CARD_DEAL     5
#define CARD_AT_DECK  6
#define CARD_FLY_HOME 7
#define CARD_HOME     8
#define CARD_SETTLE   9
#define CARD_FLY_OFF  0xa

typedef struct {
    s32 v[5];
} five;

typedef struct OamAttrTmpl {
    u32 attr0;
    u16 attr2;
    u16 attr3;
} OamAttrTmpl;

extern "C" {
extern OamEntry* s_card_obj_sprites[];
extern OamEntry* s_mg_card_sprites[];
extern void hud_render_sprite(OamEntry* sprite, int x, int y, int a3, int a4);
extern "C" void* s_card_payout_highlight_row0_sprites[];
extern "C" void* s_card_payout_highlight_row1_sprites[];
extern "C" void* s_card_payout_highlight_row2_sprites[];
extern "C" void* s_card_payout_highlight_row3_sprites[];
extern "C" void* s_card_payout_highlight_row4_sprites[];
extern "C" void* s_card_payout_highlight_row5_sprites[];
int s_card_face_weights[6] = { 5, 5, 5, 5, 5, 5 };
OamEntry** s_card_payout_highlight_sprites[] = {
    (OamEntry**)s_card_payout_highlight_row0_sprites, (OamEntry**)s_card_payout_highlight_row1_sprites,
    (OamEntry**)s_card_payout_highlight_row2_sprites, (OamEntry**)s_card_payout_highlight_row3_sprites,
    (OamEntry**)s_card_payout_highlight_row4_sprites, (OamEntry**)s_card_payout_highlight_row5_sprites
};
int s_card_hand_payouts[7] = { 0, 2, 3, 4, 6, 8, 16 };
unsigned short s_card_face_sprites[36] = { 0, 0, 0, 0, 0, 0,  1, 2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2,
                                           8, 7, 0, 1, 2, 10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0 };
extern "C" OamEntry s_card_hud_sprite0[];
extern "C" OamEntry s_card_hud_sprite1[];
OamEntry* s_card_hud_sprites[] = { s_card_hud_sprite0, s_card_hud_sprite1 };
extern int s_card_select_locked[];
extern int s_card_swap_requested;
extern int s_card_unused_flag;
extern const five s_card_hand_order;
extern void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
extern void mg_draw_score_tally(void* sprites, int x, int y, int score);
extern "C" OamEntry s_card_payout_overlay_oam[];
OamEntry* s_card_payout_overlay_sprite = s_card_payout_overlay_oam;
extern void mg_save_record_pair(int first, int second);
extern void mg_show_banner(int file, int x, int y, int screen, int priority, s16 style);
extern void mg_submit_score(int score);
extern void mg_set_shared_state(int state);
extern int s_mg_coins_bet_placed;
extern int s_card_draws_left;
extern int g_mg_coins_in_play;
extern void free_gfx_slots_by_id(int arg);
extern s16 g_mg_coins_status;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern void* load_file(int);
extern int get_game_language(void);
extern void decompress_lz16(void*, void*);
}
void mg_coins_update(void);
extern void mg_coins_start_payout(int count);
extern void mg_coins_reset(void);
extern void load_card2_sub_bg3(void*);

void* d_sc_mg_card_c_class_init()
{
    return new dScMgCard_c;
}

s32 dScMgCard_c::init_resources()
{
    void *main_tiles, *main_palette, *sub_tiles, *sub_palette;
    int pos[2];

    mg_set_top_screen_y_offset(CARD_TOP_SCREEN_Y_OFFSET);
    load_card2_sub_bg3(this);
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    main_tiles = load_file(ASSET_D_2D_MG_CARD_UP_NCG_BIN);
    main_palette = load_file(ASSET_D_2D_MG_CARD_UP_NCL_BIN);
    sub_tiles = load_file(s_card_ncg_by_language[get_game_language()]);
    sub_palette = load_file(ASSET_D_2D_MG_CARD_NCL_BIN);
    decompress_lz16(main_tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(main_palette, 0, CARD_MAIN_OBJ_PLTT_BYTES);
    decompress_lz16(sub_tiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(sub_palette, 0, CARD_SUB_OBJ_PLTT_BYTES);
    deallocate(main_tiles);
    deallocate(main_palette);
    deallocate(sub_tiles);
    deallocate(sub_palette);
    G2_SetBlendAlpha(0, 1, CARD_BLEND_EVA, CARD_BLEND_EVB);
    G2S_BlendNone();

    {
        OamAttrTmpl* entry = (OamAttrTmpl*)s_card_payout_overlay_sprite;
        u16 last;
        do {
            entry->attr0 = (entry->attr0 & ~CARD_OAM_MODE_MASK) | CARD_OAM_MODE_XLU;

            u16 bits = entry->attr2;
            entry->attr2 = (bits & ~CARD_OAM_PALETTE_MASK);
            last = entry->attr3;
            entry++;
        } while (last != CARD_OAM_TMPL_END);
    }

    G2_SetBG0Priority(1);

    camera_init_dealer_view(&m_camera);
    if (m_dealer.load() == 0)
        return 0;

    {
        int y = CARD_ROW_FIRST_X;
        int i;
        for (i = 0; i < CARD_HAND_SIZE; i++) {
            pos[0] = y << 12;
            pos[1] = FX32_CONST(128);
            m_array1[i].deal_in(pos);
            pos[1] = FX32_CONST(16);
            m_array2[i].deal_in(pos);
            y += CARD_ROW_STEP;
        }
    }

    m_state = 0;
    m_state_timer = 0;
    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
    {
        int r = mg_get_saved_record1();
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = r;
    }
    m_score = 0;
    mg_place_banners_on_top_screen();
    start_round(-1);
    return 1;
}

void dScMgCard_c::start_round(int mode)
{
    int i;

    m_deal_count = 0;
    m_player_hand_face = CARD_NO_FACE;
    m_player_hand_face2 = CARD_NO_FACE;
    m_dealer_hand_face = CARD_NO_FACE;
    m_dealer_hand_face2 = CARD_NO_FACE;
    m_dealer.start_shuffle(4, CARD_HAND_SIZE, &m_deal_count);

    m_dealer.m_reserved = 1;
    m_dealer.m_hand = 2;
    dScMgCard_c::fill_weights(CARD_FACE_START_WEIGHT);

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        m_array1[i].redeal();
        m_array2[i].redeal();
    }

    mg_coins_reset();

    g_mg_coins_show_delta = 1;
    s_card_swap_requested = 0;
    s_card_select_locked[0] = 0;
    s_card_unused_flag = 0;
    m_unused_flag = 0;
    s_card_draws_left = 1;
    m_state = 1;
}

int dScMgCard_c::can_end_state(int mode)
{
    switch (m_state) {
        case CARD_END_SHOW_RESULT: {
            int r = dScMgCard_c::compare_hands(m_array1, m_array2);
            if (r == -1)
                free_gfx_slots_by_id(MG_BANNER_TOO_BAD);
            else if (r == 1)
                free_gfx_slots_by_id(MG_BANNER_YOU_WIN);
            m_state_timer = 0;
            m_state += 1;
            break;
        }
        case CARD_END_PAYOUT:
            if (m_dealer.is_idle() != 0) {
                int r = dScMgCard_c::compare_hands(m_array1, m_array2);
                if (r == -1) {
                    mg_coins_start_lose();
                    m_state_timer = 0;
                } else if (r == 1) {
                    int v = s_card_hand_payouts[dScMgCard_c::evaluate_hand(m_array1, 0)];
                    mg_coins_start_payout(v * g_mg_coins_in_play);
                    m_state_timer = 0;
                } else {
                    mg_coins_start_refund();
                    m_state_timer = CARD_HALF_SECOND;
                }
                m_state += 1;
            }
            break;
        case CARD_END_WAIT_COINS:
            if (g_mg_coins_status == 1) {
                int r = dScMgCard_c::compare_hands(m_array1, m_array2);
                dScMgCard_c::evaluate_hand(m_array1, 0);
                if (r == -1) {
                    m_state += 1;
                } else {
                    return 1;
                }
            } else {
                if (approach_linear2(m_state_timer, 0, 1) != 0)
                    free_gfx_slots_by_id(MG_BANNER_NONE);
            }
            break;
        case CARD_END_CHECK_CREDITS: {
            int i;
            dScMgBase_c* g = g_mg_scene;
            if ((g != 0 ? g->m_credits : 0) != 0)
                return 1;
            for (i = 0; i < CARD_HAND_SIZE; i++) {
                m_array1[i].fly_off();
                m_array2[i].fly_off();
            }
            m_state_timer = CARD_ONE_SECOND;
            m_state += 1;
            break;
        }
        case CARD_END_WAIT_FLY_OFF:
            if (approach_linear2(m_state_timer, 0, 1) != 0)
                return 1;
            break;
    }
    return 0;
}

void dScMgCard_c::on_deal_done()
{
    int x = m_hud_score;
    int v;
    if (x < 5) {
        v = 1;
    } else if (x < 10) {
        v = 2;
    } else if (x < 15) {
        v = 3;
    } else {
        v = 4;
    }
    mg_coins_raise_bet(v);
}

void dScMgCard_c::update_state()
{
    int cnt3;
    int i;
    int j;
    int k;
    int n;
    int ok;
    int idx;
    int touch_x;
    int touch_y;
    int r;
    int a;
    int b;
    int dealer_hand;
    int player_hand;
    dScMgBase_c* g;
    int credits;
    int score;
    s16 cnt;

    switch (m_state) {
        case CARD_ROUND_START:
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
            if (m_dealer.m_is_busy() != 0)
                m_state++;
            break;
        case CARD_ROUND_DEAL_IN:
            if (m_dealer.is_idle() != 0) {
                m_state_timer = CARD_DEAL_PAUSE_FRAMES;
                m_state++;
            } else {
                cnt = m_deal_count;
                if (cnt > 0) {
                    idx = cnt - 1;
                    if (cnt != 0) {
                        if (m_array1[idx].m_state == CARD_IDLE) {
                            m_array1[idx].m_state = CARD_FLY_IN;
                            m_array2[idx].m_state = CARD_FLY_IN;
                        }
                    }
                }
            }
            break;
        case CARD_ROUND_PAUSE:
            m_state_timer--;
            if (m_state_timer == 0)
                m_state++;
            break;
        case CARD_ROUND_PICK:
            ok = 0;
            if (g_touch_info[g_active_player_slot].held != 0 && g_touch_info[g_active_player_slot].edge != 0)
                ok = 1;
            if (ok != 0 && dScMgCard_c::all_lifted(m_array1) != 0 && s_card_select_locked[0] == 0) {
                touch_x = g_touch_info[g_active_player_slot].x;
                touch_y = g_touch_info[g_active_player_slot].y;
                if (dScMgCard_c::all_in_state(m_array1, CARD_IN_HAND) != 0) {
                    r = touch_x - CARD_HUD_X;
                    if (r < 0)
                        r = -r;
                    if (r < CARD_BUTTON_HALF_W) {
                        r = touch_y - CARD_HUD_Y;
                        if (r < 0)
                            r = -r;
                        if (r < CARD_BUTTON_HALF_H) {
                            s_card_swap_requested = 1;
                            s_card_select_locked[0] = 1;
                            m_state++;
                            s_mg_coins_bet_placed = 1;
                            Audio::play_bank2_2_d(NCS_SE_MGM_C_CHANGE);
                            g = g_mg_scene;
                            credits = g ? g->m_credits : 0;
                            score = g ? g->m_hud_score : 0;
                            mg_save_record_pair(credits, score);
                        }
                    }
                } else {
                    r = touch_x - CARD_HUD_X;
                    if (r < 0)
                        r = -r;
                    if (r < CARD_BUTTON_HALF_W) {
                        r = touch_y - CARD_HUD_Y;
                        if (r < 0)
                            r = -r;
                        if (r < CARD_BUTTON_HALF_H) {
                            s_card_swap_requested = 1;
                            s_card_select_locked[0] = 1;
                            m_state++;
                            s_mg_coins_bet_placed = 1;
                            Audio::play_bank2_2_d(NCS_SE_MGM_C_CHANGE);
                            g = g_mg_scene;
                            credits = g ? g->m_credits : 0;
                            score = g ? g->m_hud_score : 0;
                            mg_save_record_pair(credits, score);
                            cnt3 = 0;
                            i = cnt3;
                            do {
                                r = m_array1[i].m_state;
                                i++;
                                if (r == CARD_SELECTED)
                                    cnt3++;
                            } while (i < CARD_HAND_SIZE);
                            if (cnt3 < CARD_MULTI_SWAP_MIN)
                                Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ONLY);
                            else
                                Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ALL1);
                        }
                    }
                }
            }
            break;
        case CARD_ROUND_PLAYER_DRAW:
            if (s_card_select_locked[0] != 0 && dScMgCard_c::all_in_state(m_array1, CARD_IN_HAND) != 0
                && m_dealer.is_idle() != 0) {
                m_state++;
            } else if (m_dealer.is_idle() != 0) {
                r = dScMgCard_c::count_in_state(m_array1, CARD_AT_DECK);
                if (r != 0) {
                    m_deal_count = 0;
                    m_dealer.m_reserved = 0;
                    m_dealer.start_deal((s16)r, &m_deal_count);
                }
            } else {
                r = dScMgCard_c::find_in_state(m_array1, CARD_AT_DECK);
                if (r > -1 && m_deal_count != 0) {
                    m_array1[r].m_state = CARD_DEAL;
                    m_deal_count--;
                }
            }
            break;
        case CARD_ROUND_MARK_DEALER:
            dScMgCard_c::mark_singles(m_array2);
            m_state++;
            break;
        case CARD_ROUND_DEALER_DRAW:
            if (dScMgCard_c::all_in_state(m_array2, CARD_FLY_IN) != 0 && m_dealer.is_idle() != 0) {
                s_card_draws_left--;
                if (s_card_draws_left == 0) {
                    m_state++;
                } else {
                    m_state = CARD_ROUND_PICK;
                    s_card_swap_requested = 0;
                    s_card_select_locked[0] = 0;
                    s_card_unused_flag = 0;
                }
            } else if (m_dealer.is_idle() != 0) {
                r = dScMgCard_c::count_in_state(m_array2, CARD_AT_DECK);
                if (r != 0) {
                    m_deal_count = 0;
                    m_dealer.m_reserved = 0;
                    m_dealer.start_deal((s16)r, &m_deal_count);
                }
            } else {
                r = dScMgCard_c::find_in_state(m_array2, CARD_AT_DECK);
                if (r > -1 && m_deal_count != 0) {
                    m_array2[r].m_state = CARD_DEAL;
                    m_deal_count--;
                }
            }
            break;
        case CARD_ROUND_REVEAL:
            j = 0;
            m_prompt_enabled = j;
            do {
                m_array2[j].m_state = CARD_IN_HAND;
                j++;
            } while (j < CARD_HAND_SIZE);
            m_state++;
            break;
        case CARD_ROUND_ARRANGE:
            a = dScMgCard_c::arrange_hand(m_array1);
            b = dScMgCard_c::arrange_hand(m_array2);
            if (a != 0 || b != 0)
                Audio::play_bank2_2_d(NCS_SE_MGM_C_SORT);
            m_state++;
            break;
        case CARD_ROUND_WAIT_HOME:
            if (dScMgCard_c::all_in_state(m_array1, CARD_HOME) != 0
                && dScMgCard_c::all_in_state(m_array2, CARD_HOME) != 0) {
                m_state_timer = CARD_LIFT_DELAY_FRAMES;
                m_state++;
            }
            break;
        case CARD_ROUND_LIFT:
            m_state_timer--;
            if (m_state_timer == 0) {
                k = 0;
                do {
                    m_array1[k].m_lift_flag = 1;
                    m_array2[k].m_lift_flag = 1;
                    k++;
                } while (k < CARD_HAND_SIZE);
                dScMgCard_c::settle_hand(m_array1);
                dScMgCard_c::settle_hand(m_array2);
                Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_POKER);
                m_state_timer = CARD_ONE_SECOND;
                m_state++;
            }
            break;
        case CARD_ROUND_SHOW_RANKS:
            m_state_timer--;
            if (m_state_timer == 0) {
                dealer_hand = dScMgCard_c::evaluate_hand(m_array2, &m_dealer_hand_face);
                player_hand = dScMgCard_c::evaluate_hand(m_array1, &m_player_hand_face);
                if (s_card_select_locked[0] != 0 && s_card_select_locked[0] != 0) {
                    mg_show_banner(
                            dealer_hand + MG_BANNER_NO_PAIR,
                            CARD_BANNER_X,
                            CARD_DEALER_BANNER_Y,
                            0,
                            -1,
                            MG_BANNER_STYLE_SLIDE_TOP
                    );
                    mg_show_banner(
                            player_hand + MG_BANNER_NO_PAIR,
                            CARD_BANNER_X,
                            CARD_PLAYER_BANNER_Y,
                            0,
                            -1,
                            MG_BANNER_STYLE_SLIDE_BOTTOM
                    );
                    if (dealer_hand != player_hand) {
                        m_dealer_hand_face = CARD_NO_FACE;
                        m_dealer_hand_face2 = CARD_NO_FACE;
                        m_player_hand_face = CARD_NO_FACE;
                        m_player_hand_face2 = CARD_NO_FACE;
                    } else if (m_dealer_hand_face != m_player_hand_face) {
                        m_dealer_hand_face2 = CARD_NO_FACE;
                        m_player_hand_face2 = CARD_NO_FACE;
                    }
                }
                r = dScMgCard_c::compare_hands(m_array1, m_array2);
                if (r == -1) {
                    g = g_mg_scene;
                    credits = g ? g->m_credits : 0;
                    score = g ? g->m_hud_score : 0;
                    mg_save_record_pair(credits, score - 1);
                    m_state_timer = CARD_RESULT_DELAY;
                } else if (r == 1) {
                    g = g_mg_scene;
                    {
                        int* tbl = s_card_hand_payouts;
                        int scale;
                        int prod;
                        credits = g ? g->m_credits : 0;
                        r = tbl[player_hand];
                        scale = g_mg_coins_in_play;
                        prod = r * scale + credits;
                        r = g ? g->m_hud_score : 0;
                        mg_save_record_pair(prod, r + 1);
                    }
                    m_state_timer = CARD_HALF_SECOND;
                } else {
                    m_state_timer = CARD_RESULT_DELAY;
                }
                m_state++;
            }
            break;
        case CARD_ROUND_RESOLVE:
            m_state_timer--;
            if (m_state_timer == 0) {
                r = dScMgCard_c::compare_hands(m_array1, m_array2);
                if (r == -1) {
                    m_dealer.play_lose();
                    g = g_mg_scene;
                    if (g != 0) {
                        if (g->m_hud_score > 0) {
                            g->m_hud_score = g->m_hud_score - 1;
                        }
                    }
                    mg_set_shared_state(MG_STATE_LOSE);
                } else if (r == 1) {
                    m_dealer.play_win();
                    g = g_mg_scene;
                    if (g != 0) {
                        if (g->m_hud_score < MG_COUNTER_MAX) {
                            g->m_hud_score++;
                        }
                        score = g->m_hud_score;
                        if (score > g->m_best_hud_score)
                            g->m_best_hud_score = score;
                    }
                    mg_submit_score(m_hud_score);
                    mg_set_shared_state(MG_STATE_WIN);
                } else {
                    mg_set_shared_state(MG_STATE_DRAW);
                    Audio::play_bank2_2_d(NCS_SE_MGM_L_DRAW);
                    Audio::play_bank2_2_d(NCS_SE_MGM_CASINO_DRAW);
                }
                m_prompt_enabled = 0;
                m_state_timer = 0;
                m_state++;
            }
            break;
    }

    for (n = 0; n < CARD_HAND_SIZE; n++) {
        m_array1[n].refresh_frame();
        m_array2[n].refresh_frame();
    }
    s_card_swap_requested = 0;
}

s32 dScMgCard_c::behavior()
{
    m_frame_counter += 1;
    m_dealer.refresh_frame();
    update_state();
    mg_coins_update();
    return 1;
}

s32 dScMgCard_c::render()
{
    int hidden_rank;
    short state;
    int i;
    int y;

    camera_init_dealer_view(&m_camera);

    state = this->m_state;
    if (state > CARD_ROUND_PAUSE && state < CARD_END_CHECK_CREDITS) {
        hidden_rank = -1;
        if (state > CARD_END_SHOW_RESULT) {
            if (this->m_frame_counter & CARD_BLINK_BIT) {
                if (dScMgCard_c::compare_hands(m_array1, m_array2) == 1) {
                    hidden_rank = CARD_RANK_FIVE_OF_KIND - dScMgCard_c::evaluate_hand(m_array1, 0);
                }
            }
        }

        i = 0;
        y = CARD_PAYOUT_ROW_Y;
        for (; i < CARD_NUM_FACES; i++) {
            if (i != hidden_rank)
                render_oam_main_screen(s_card_payout_row_sprites[i], CARD_PAYOUT_SPRITE_X, y, -1, -1);
            y += CARD_PAYOUT_ROW_STEP;
        }

        render_oam_main_screen(
                s_card_payout_overlay_sprite, CARD_PAYOUT_SPRITE_X, CARD_PAYOUT_OVERLAY_Y, -1, -1
        );
    }

    draw_credits(CARD_CREDITS_X, CARD_CREDITS_Y, 0);
    draw_score_tally(CARD_TALLY_X, CARD_TALLY_Y, 1);

    if (this->m_score < this->m_hud_score)
        this->m_score = this->m_hud_score;
    mg_submit_score(this->m_score);

    mg_coins_draw();

    render_hud();

    {
        int k;
        for (k = CARD_HAND_SIZE - 1; k >= 0; k--) {
            unsigned char face_test = m_array1[k].m_value;
            if ((this->m_player_hand_face != face_test && this->m_player_hand_face2 != face_test)
                || (this->m_frame_counter & CARD_BLINK_BIT))
                m_array1[k].render();
        }
    }

    {
        int k;
        for (k = CARD_HAND_SIZE - 1; k >= 0; k--) {
            unsigned char face_test = m_array2[k].m_value;
            if ((this->m_dealer_hand_face != face_test && this->m_dealer_hand_face2 != face_test)
                || (this->m_frame_counter & CARD_BLINK_BIT))
                m_array2[k].render();
        }
    }

    m_dealer.draw_self();
    return 1;
}

s32 dScMgCard_c::cleanup_resources()
{
    s_card_swap_requested = 0;
    s_card_select_locked[0] = 0;
    s_card_unused_flag = 0;
    return 1;
}

void dScMgCard_c::fill_weights(int v)
{
    int i;
    for (i = 0; i < CARD_NUM_FACES; i++) {
        s_card_face_weights[i] = v;
    }
}

int dScMgCard_c::draw_card_value(void)
{
    int value = 0;
    int sum = 0;
    int i;
    for (i = 0; i < CARD_NUM_FACES; i++) {
        sum += s_card_face_weights[i];
    }

    sum = RAND_FX_SCALE(sum);
    for (i = 0; i < CARD_NUM_FACES; i++) {
        sum -= s_card_face_weights[i];
        if (sum < 0) {
            value = i & 0xff;
            s_card_face_weights[i] -= 1;
            break;
        }
    }

    return value;
}

int dScMgCard_c::find_in_state(const dMgCardObj_c* hand, int state)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state == hand->m_state)
            return i;
        hand++;
    }
    return -1;
}

int dScMgCard_c::count_in_state(const dMgCardObj_c* hand, int state)
{
    int count = 0;
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state == hand->m_state)
            count++;
        hand++;
    }
    return count;
}

int dScMgCard_c::all_in_state(const dMgCardObj_c* hand, int state)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state != hand->m_state)
            return 0;
        hand++;
    }
    return 1;
}

int dScMgCard_c::all_lifted(const dMgCardObj_c* hand)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (hand->m_lift < FX32_CONST(4))
            return 0;
        hand++;
    }
    return 1;
}

int dScMgCard_c::compare_hands(const dMgCardObj_c* hand_a, const dMgCardObj_c* hand_b)
{
    short counts_a[CARD_NUM_FACES];
    short counts_b[CARD_NUM_FACES];
    short* count_a = (short*)(int)counts_a;
    short* count_b = (short*)(int)counts_b;
    int best_count_a, next_count_a;
    short best_face_a, next_face_a;
    int best_count_b, next_count_b;
    short best_face_b, next_face_b;
    int i;
    short face_temp;

    count_a[0] = 0;
    count_a[1] = 0;
    count_a[2] = 0;
    count_a[3] = 0;
    count_a[CARD_LAST_FACE - 1] = 0;
    count_a[CARD_LAST_FACE] = 0;
    count_b[0] = 0;
    count_b[1] = 0;
    count_b[2] = 0;
    count_b[3] = 0;
    count_b[CARD_LAST_FACE - 1] = 0;
    count_b[CARD_LAST_FACE] = 0;

    best_count_a = 0;
    best_face_a = CARD_NO_FACE;
    next_count_a = 0;
    next_face_a = CARD_NO_FACE;
    best_count_b = 0;
    next_count_b = 0;
    best_face_b = CARD_NO_FACE;
    next_face_b = CARD_NO_FACE;

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        counts_a[hand_a->m_value]++;
        hand_a++;
        counts_b[hand_b->m_value]++;
        hand_b++;
    }

    for (i = 0; i < CARD_NUM_FACES; i++) {
        if (best_count_a <= counts_a[i]) {
            next_count_a = best_count_a;
            next_face_a = best_face_a;
            best_count_a = counts_a[i];
            best_face_a = i;
        } else if (next_count_a <= counts_a[i]) {
            next_count_a = counts_a[i];
            next_face_a = i;
        }
        if (best_count_b <= counts_b[i]) {
            next_count_b = best_count_b;
            next_face_b = best_face_b;
            best_count_b = counts_b[i];
            best_face_b = i;
        } else if (next_count_b <= counts_b[i]) {
            next_count_b = counts_b[i];
            next_face_b = i;
        }
    }

    if (best_count_a == next_count_a && best_face_a < next_face_a) {
        face_temp = best_face_a;
        best_face_a = next_face_a;
        next_face_a = face_temp;
    }
    if (best_count_b == next_count_b && best_face_b < next_face_b) {
        face_temp = best_face_b;
        best_face_b = next_face_b;
        next_face_b = face_temp;
    }

    if (best_count_a > best_count_b)
        return 1;
    if (best_count_a < best_count_b)
        return -1;
    if (next_count_a > next_count_b)
        return 1;
    if (next_count_a < next_count_b)
        return -1;
    if (best_count_a == 1 && best_count_b == 1)
        return 0;
    if (best_face_a > best_face_b)
        return 1;
    if (best_face_a < best_face_b)
        return -1;
    if (next_count_a == 1 && next_count_b == 1)
        return 0;
    if (next_face_a > next_face_b)
        return 1;
    if (next_face_a < next_face_b)
        return -1;
    return 0;
}

int dScMgCard_c::evaluate_hand(const dMgCardObj_c* hand, s16* out)
{
    s16 counts[CARD_NUM_FACES] = { 0 };
    int i;
    int j;
    int result = 0;
    int best_count = 0;
    int next_count = 0;
    s16 best_face = CARD_NO_FACE;
    s16 next_face = best_face;

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        counts[hand->m_value]++;
        hand++;
    }

    for (j = 0; j < CARD_NUM_FACES; j++) {
        s16 count = counts[j];
        if (best_count <= count) {
            next_count = best_count;
            next_face = best_face;
            best_count = count;
            best_face = j;
        } else if (next_count <= count) {
            next_count = count;
            next_face = j;
        }
    }

    if (best_count == next_count && best_face < next_face) {
        s16 face_temp = best_face;
        best_face = next_face;
        next_face = face_temp;
    }

    switch (best_count) {
        case 2:
            result = (next_count == CARD_PAIR_SIZE) ? CARD_RANK_TWO_PAIR : CARD_RANK_PAIR;
            break;
        case 3:
            result = (next_count == CARD_PAIR_SIZE) ? CARD_RANK_FULL_HOUSE : CARD_RANK_THREE_OF_KIND;
            break;
        case 4:
            result = CARD_RANK_FOUR_OF_KIND;
            break;
        case 5:
            result = CARD_RANK_FIVE_OF_KIND;
            break;
        default:
            break;
    }

    if (out != 0) {
        if (best_count > 1)
            out[0] = best_face;
        if (next_count > 1)
            out[1] = next_face;
    }
    return result;
}

void dScMgCard_c::mark_singles(dMgCardObj_c* hand)
{
    int i;
    dMgCardObj_c* card;
    short counts[CARD_NUM_FACES];
    short* count = (short*)(int)counts;
    count[0] = 0;
    count[1] = 0;
    count[2] = 0;
    count[3] = 0;
    count[CARD_LAST_FACE - 1] = 0;
    count[CARD_LAST_FACE] = 0;
    card = hand;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        counts[card->m_value]++;
        card++;
    }
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (counts[hand->m_value] == 1)
            hand->m_state = CARD_DISCARD;
        hand++;
    }
}

int dScMgCard_c::arrange_hand(dMgCardObj_c* hand)
{
    s16 counts[CARD_NUM_FACES];
    five order;
    s16 i;
    s32 j;
    s32 t;
    s32 n;
    dMgCardObj_c* p;
    s16* count;
    s32 best_count;
    s32 next_count;
    s32 best_face;
    s32 next_face;
    best_count = 0;
    count = (s16*)(u32)counts;
    count[0] = best_count;
    count[1] = best_count;
    count[2] = best_count;
    count[3] = best_count;
    count[CARD_LAST_FACE - 1] = best_count;
    best_face = CARD_NO_FACE;
    next_count = best_count;
    next_face = best_face;
    i = best_count;
    count[CARD_LAST_FACE] = best_count;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        s32 idx = hand[i].m_value;
        counts[idx] = (s16)(counts[idx] + 1);
    }
    p = hand;

    for (i = 0; i < CARD_NUM_FACES; i++) {
        s32 v = counts[i];
        if (best_count <= v) {
            next_count = best_count;
            next_face = best_face;
            best_count = v;
            best_face = i;
        } else if (next_count <= v) {
            next_count = v;
            next_face = i;
        }
    }

    if (best_count == next_count) {
        if (best_count > 1) {
            if (next_count > 1) {
                p = hand;
                for (t = 0; t < CARD_HAND_SIZE; t++) {
                    s32 c = p->m_value;
                    if (best_face == c) {
                        break;
                    }
                    if (next_face == c) {
                        s32 face_test = next_face;
                        next_face = best_face;
                        best_face = face_test;
                        break;
                    }
                    p++;
                }
            }
        }
    }
    order = s_card_hand_order;
    n = CARD_HAND_SIZE - 1;

    {
        do {
            s32 k = 0;
            while (k < n) {
                s32 v1 = order.v[k];
                dMgCardObj_c* card_a = &hand[v1];
                s32 u1 = card_a->m_value;
                s32 next = k + 1;
                s32 v2;
                dMgCardObj_c* card_b = &hand[order.v[next]];
                s32 u2 = card_b->m_value;
                if (u1 == best_face && best_count > 1)
                    u1 = CARD_SORT_KEY_BEST;
                else if (u1 == next_face && next_count > 1)
                    u1 = CARD_SORT_KEY_NEXT;
                else
                    u1 = 0;
                if (u2 == best_face && best_count > 1)
                    u2 = CARD_SORT_KEY_BEST;
                else if (u2 == next_face && next_count > 1)
                    u2 = CARD_SORT_KEY_NEXT;
                else
                    u2 = 0;
                if (u1 > u2) {
                    order.v[k] = order.v[next];
                    order.v[next] = v1;
                }

                k++;
            }

            n = n - 1;
        } while (n > 0);
    }

    {
        dMgCardObj_c* q = hand;
        for (j = 0; j < CARD_HAND_SIZE; j++) {
            s32 c = q->m_value;
            if ((best_face == c && best_count > 1) || (next_face == c && next_count > 1))
                q->m_combo_flag = 1;
            else
                q->m_combo_flag = 0;
            q++;
        }
    }
    for (j = 0; j < CARD_HAND_SIZE; j++) {
        s32 v = order.v[j];
        dMgCardObj_c* ptr = &hand[v];
        ptr->set_home(j);
    }

    for (j = 0; j < CARD_HAND_SIZE; j++) {
        if (j != order.v[j]) {
            return 1;
        }
    }

    return 0;
}

void dScMgCard_c::settle_hand(dMgCardObj_c* hand)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        hand->m_state = CARD_SETTLE;
        hand++;
    }
}

void dMgCardObj_c::deal_in(const s32* src)
{
    FxVec2 delta;
    FxVec2 step;
    m_pos.x = src[0];
    m_pos.y = src[1];
    {
        FxVec2* b = &m_pos;
        m_target = *b;
    }
    m_pos.y = get_offscreen_y();
    m_pos.x = FX32_CONST(128);
    delta.set_diff(&m_target, &m_pos);
    step.set_scaled(&delta, FX32_CONST(0.0625));
    m_step = step;
    if (m_step.x < 0)
        m_step.x = -m_step.x;
    m_lift = 0;
    m_lift_flag = 0;
    m_value = dScMgCard_c::draw_card_value();
}

void dMgCardObj_c::redeal()
{
    FxVec2 delta;
    FxVec2 step;
    m_pos = m_target;
    m_pos.y = get_offscreen_y();
    m_pos.x = FX32_CONST(128);
    delta.set_diff(&m_target, &m_pos);
    step.set_scaled(&delta, FX32_CONST(0.0625));
    m_step = step;
    if (m_step.x < 0)
        m_step.x = -m_step.x;
    m_state = CARD_IDLE;
    m_lift = 0;
    m_lift_flag = 0;
    m_fly_delay = 0;
    m_combo_flag = 0;
    m_value = dScMgCard_c::draw_card_value();
}

void dMgCardObj_c::refresh_frame()
{
    int y_reached;

    if (m_state == CARD_IDLE)
        return;

    if (m_state == CARD_FLY_IN) {
        if (m_fly_delay != 0) {
            approach_linear2(m_fly_delay, 0, 1);
            return;
        }
        y_reached = approach_linear(m_pos.y, m_target.y, m_step.y);
        if (approach_linear(m_pos.x, m_target.x, m_step.x) != 0 && y_reached != 0) {
            Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ONLY);
            m_state = CARD_IN_HAND;
            m_lift_flag = 1;
        }
    }

    if (m_lift_flag != 0)
        approach_linear(m_lift, FX32_CONST(4), FX32_CONST(0.125));
    else
        approach_linear(m_lift, 0, FX32_CONST(0.125));

    {
        int state = m_state;
        if (state == CARD_SELECTED) {
            approach_linear(m_pos.y, m_target.y - FX32_CONST(16), FX32_CONST(2));
        } else if (state == CARD_DEAL) {
            y_reached = approach_linear(m_pos.y, m_target.y, m_step.y);
            if (approach_linear(m_pos.x, m_target.x, m_step.x) != 0 && y_reached != 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_C_TURN_ONLY);
                m_state = CARD_IN_HAND;
                m_lift_flag = 1;
            }
        } else if (state == CARD_IN_HAND) {
            approach_linear(m_pos.y, m_target.y, FX32_CONST(4));
        } else if (state == CARD_DISCARD && m_lift == 0) {
            int result = get_offscreen_y();
            if (approach_linear(m_pos.y, result, FX32_CONST(8)) != 0) {
                m_pos.x = FX32_CONST(128);
                m_state = CARD_AT_DECK;
                m_value = dScMgCard_c::draw_card_value();
            }
        } else if (state == CARD_FLY_HOME) {
            if (approach_linear(m_pos.x, m_home.x, FX32_CONST(6)) != 0)
                m_state = CARD_HOME;
        } else if (state == CARD_SETTLE) {
            approach_linear(m_pos.y, FX32_CONST(128), FX32_CONST(6));
        } else if (state == CARD_FLY_OFF) {
            if (approach_linear2(m_fly_delay, 0, 1) != 0)
                approach_linear(m_pos.x, m_home.x, m_step.x);
        }
    }

    if (s_card_swap_requested != 0) {
        if (m_state == CARD_SELECTED) {
            m_state = CARD_DISCARD;
            m_lift_flag = 0;
        }
        return;
    }
    if (s_card_select_locked[0] != 0)
        return;

    {
        int touch_index = g_active_player_slot;
        unsigned char touch_held;
        int touch_active = 0;
        touch_held = g_touch_info[touch_index].held;
        if (touch_held != 0 && g_touch_info[touch_index].edge != 0)
            touch_active = 1;
        if (touch_active == 0)
            return;
        {
            unsigned char state = m_state;
            if ((unsigned char)(state + 254) > 1)
                return;
            if (m_lift != FX32_CONST(4))
                return;
            {
                int touch_delta_x = g_touch_info[touch_index].x - (m_pos.x >> 12);
                int touch_delta_y = g_touch_info[touch_index].y - (m_pos.y >> 12);
                if (touch_delta_x <= CARD_TOUCH_X_MIN - 1)
                    return;
                if (touch_delta_x >= CARD_TOUCH_X_END)
                    return;
                if (touch_delta_y <= -1)
                    return;
                if (touch_delta_y >= CARD_TOUCH_Y_END)
                    return;
                if (state == CARD_IN_HAND) {
                    sound_play_bank2_2_d(NCS_SE_MGM_C_UP);
                    m_state = CARD_SELECTED;
                } else {
                    sound_play_bank2_2_d(NCS_SE_MGM_C_DOWN);
                    m_state = CARD_IN_HAND;
                }
            }
        }
    }
}

void dMgCardObj_c::render()
{
    int idx;
    unsigned short e;
    if (m_state == CARD_IDLE)
        return;
    idx = (m_value + 1) * CARD_FACE_FRAMES + (m_lift >> 12);
    e = s_card_face_sprites[idx];
    hud_render_sprite(
            s_card_obj_sprites[e],
            (m_pos.x >> 12) + CARD_SPRITE_CENTER,
            (m_pos.y >> 12) + CARD_SPRITE_CENTER,
            -1,
            -1
    );
}

s32 dMgCardObj_c::get_offscreen_y()
{
    return -FX32_CONST(96);
}

void dScMgCard_c::render_hud()
{
    short state = m_state;
    if (state > CARD_ROUND_PAUSE && state < CARD_END_CHECK_CREDITS) {
        int y = CARD_PAYOUT_ROW_BOTTOM_Y;
        int i;
        for (i = 0; i < CARD_NUM_FACES; i++) {
            int highlight = 0;
            if ((i == m_dealer_hand_face && i == m_player_hand_face)
                || (i == m_dealer_hand_face2 && i == m_player_hand_face2)) {
                if (m_frame_counter & CARD_HUD_BLINK_BIT)
                    highlight = CARD_HIGHLIGHT_PLAYER;
                else
                    highlight = CARD_HIGHLIGHT_DEALER;
            } else if (i == m_dealer_hand_face || i == m_dealer_hand_face2) {
                if (m_frame_counter & CARD_HUD_BLINK_BIT)
                    highlight = CARD_HIGHLIGHT_DEALER;
            } else if (i == m_player_hand_face || i == m_player_hand_face2) {
                if (m_frame_counter & CARD_HUD_BLINK_BIT)
                    highlight = CARD_HIGHLIGHT_PLAYER;
            }
            hud_render_sprite(s_card_payout_highlight_sprites[i][highlight], CARD_PAYOUT_X, y, -1, -1);
            y -= CARD_PAYOUT_ROW_STEP;
        }
    }
    if (m_state != CARD_ROUND_PICK)
        return;
    if (dScMgCard_c::all_lifted(m_array1) == 0)
        return;
    if (dScMgCard_c::all_in_state(m_array1, CARD_IN_HAND) == 0)
        hud_render_sprite(s_card_hud_sprites[0], CARD_HUD_X, CARD_HUD_Y, -1, -1);
    else
        hud_render_sprite(s_card_hud_sprites[1], CARD_HUD_X, CARD_HUD_Y, -1, -1);
}

void dMgCardObj_c::set_home(s32 n)
{
    m_home.x = (n * CARD_ROW_STEP + CARD_ROW_FIRST_X) << 12;
    m_home.y = FX32_CONST(128);
    m_state = CARD_FLY_HOME;
}

void dMgCardObj_c::fly_off()
{
    m_home.x = -FX32_CONST(40);
    m_home.y = m_pos.y;
    int t = m_pos.x;
    s32 ip = FX32_CONST(128) - t;
    m_fly_delay = ip / 0x10000;
    m_step.x = FX32_CONST(16);
    m_step.y = 0;
    m_state = CARD_FLY_OFF;
}

s32 dMgDilarCardObj_c::get_offscreen_y()
{
    return -FX32_CONST(96);
}

void dMgDilarCardObj_c::refresh_frame()
{
    if (m_state == CARD_IDLE)
        return;

    if (m_lift_flag != 0)
        approach_linear(m_lift, FX32_CONST(4), FX32_CONST(0.125));
    else
        approach_linear(m_lift, 0, FX32_CONST(0.125));

    u8 state = m_state;

    if (state == CARD_DEAL) {
        int y_moving = approach_linear(m_pos.y, m_target.y, m_step.y);
        int x_moving = approach_linear(m_pos.x, m_target.x, m_step.x);
        if (y_moving == 0)
            return;
        if (x_moving != 0)
            m_state = CARD_FLY_IN;
        return;
    }

    if (state == CARD_DISCARD && m_lift == 0) {
        int v = get_offscreen_y();
        int x_moving = approach_linear(m_pos.y, v, FX32_CONST(8));
        if (x_moving == 0)
            return;
        m_pos.x = FX32_CONST(128);
        m_state = CARD_AT_DECK;
        m_value = dScMgCard_c::draw_card_value();
        return;
    }

    if (state == CARD_FLY_HOME) {
        int x_moving = approach_linear(m_pos.x, m_home.x, FX32_CONST(6));
        if (x_moving != 0)
            m_state = CARD_HOME;
        return;
    }

    if (state == CARD_SETTLE) {
        approach_linear(m_pos.y, FX32_CONST(16), FX32_CONST(6));
        return;
    }

    if (state == CARD_FLY_IN) {
        if (m_fly_delay != 0) {
            approach_linear2(m_fly_delay, 0, 1);
            return;
        }
        approach_linear(m_pos.y, m_target.y, m_step.y);
        approach_linear(m_pos.x, m_target.x, m_step.x);
        return;
    }

    if (state != CARD_FLY_OFF)
        return;

    if (approach_linear2(m_fly_delay, 0, 1) == 0)
        return;

    approach_linear(m_pos.x, m_home.x, m_step.x);
}

void dMgDilarCardObj_c::render()
{
    int k;
    if (m_state == CARD_IDLE)
        return;
    k = s_card_face_sprites[(m_value + 1) * CARD_FACE_FRAMES + (m_lift >> 12)];
    hud_render_sprite(
            s_card_obj_sprites[k],
            (m_pos.x >> 12) + CARD_SPRITE_CENTER,
            (m_pos.y >> 12) + CARD_SPRITE_CENTER,
            -1,
            -1
    );
}

dMgDilarCardObj_c::~dMgDilarCardObj_c()
{ }

#pragma push

#pragma auto_inline on
dMgCardObj_c::~dMgCardObj_c()
{ }
#pragma pop

OamEntry* s_card_obj_sprites[15]
        = { s_mg_card_sprites[0],   s_mg_card_sprites[1],   s_mg_card_sprites[2],   s_mg_card_sprites[5],
            s_mg_card_sprites[6],   s_mg_card_sprites[0xd], s_mg_card_sprites[0xe], s_mg_card_sprites[0xb],
            s_mg_card_sprites[0xc], s_mg_card_sprites[7],   s_mg_card_sprites[8],   s_mg_card_sprites[9],
            s_mg_card_sprites[0xa], s_mg_card_sprites[3],   s_mg_card_sprites[4] };

OamEntry s_card_payout_overlay_oam[8] = {
    { 0x00cc, 0xc1dc, 0x0008, 0x0000 }, { 0x80cc, 0x401c, 0x0010, 0x0000 },
    { 0x80ec, 0x401c, 0x0090, 0x0000 }, { 0x400c, 0xc1dc, 0x0108, 0x0000 },
    { 0x800c, 0x401c, 0x0110, 0x0000 }, { 0x402c, 0x41dc, 0x0188, 0x0000 },
    { 0x402c, 0x41fc, 0x018c, 0x0000 }, { 0x002c, 0x001c, 0x0190, 0xffff },
};

OamEntry s_card_hud_sprite0[22] = {
    { 0x40f8, 0x81c0, 0x01c0, 0x0000 }, { 0x40f8, 0x81e0, 0x01c4, 0x0000 },
    { 0x40f8, 0x8000, 0x01c8, 0x0000 }, { 0x40f8, 0x8020, 0x01cc, 0x0000 },
    { 0x80f0, 0x41b8, 0x0106, 0x0000 }, { 0x80f0, 0x4040, 0x0108, 0x0000 },
    { 0x80f0, 0x41d8, 0x0107, 0x0000 }, { 0x80f0, 0x41e0, 0x0107, 0x0000 },
    { 0x80f0, 0x41e8, 0x0107, 0x0000 }, { 0x80f0, 0x41f0, 0x0107, 0x0000 },
    { 0x80f0, 0x41f8, 0x0107, 0x0000 }, { 0x80f0, 0x4000, 0x0107, 0x0000 },
    { 0x80f0, 0x4008, 0x0107, 0x0000 }, { 0x80f0, 0x4010, 0x0107, 0x0000 },
    { 0x80f0, 0x4018, 0x0107, 0x0000 }, { 0x80f0, 0x4020, 0x0107, 0x0000 },
    { 0x80f0, 0x4028, 0x0107, 0x0000 }, { 0x80f0, 0x41d0, 0x0107, 0x0000 },
    { 0x80f0, 0x4030, 0x0107, 0x0000 }, { 0x80f0, 0x41c8, 0x0107, 0x0000 },
    { 0x80f0, 0x4038, 0x0107, 0x0000 }, { 0x80f0, 0x41c0, 0x0107, 0xffff },
};
OamEntry s_card_hud_sprite1[22] = {
    { 0x40f8, 0x81c0, 0x0180, 0x0000 }, { 0x40f8, 0x81e0, 0x0184, 0x0000 },
    { 0x40f8, 0x8000, 0x0188, 0x0000 }, { 0x40f8, 0x8020, 0x018c, 0x0000 },
    { 0x80f0, 0x41b8, 0x0106, 0x0000 }, { 0x80f0, 0x4040, 0x0108, 0x0000 },
    { 0x80f0, 0x41d8, 0x0107, 0x0000 }, { 0x80f0, 0x41e0, 0x0107, 0x0000 },
    { 0x80f0, 0x41e8, 0x0107, 0x0000 }, { 0x80f0, 0x41f0, 0x0107, 0x0000 },
    { 0x80f0, 0x41f8, 0x0107, 0x0000 }, { 0x80f0, 0x4000, 0x0107, 0x0000 },
    { 0x80f0, 0x4008, 0x0107, 0x0000 }, { 0x80f0, 0x4010, 0x0107, 0x0000 },
    { 0x80f0, 0x4018, 0x0107, 0x0000 }, { 0x80f0, 0x4020, 0x0107, 0x0000 },
    { 0x80f0, 0x4028, 0x0107, 0x0000 }, { 0x80f0, 0x41d0, 0x0107, 0x0000 },
    { 0x80f0, 0x4030, 0x0107, 0x0000 }, { 0x80f0, 0x41c8, 0x0107, 0x0000 },
    { 0x80f0, 0x4038, 0x0107, 0x0000 }, { 0x80f0, 0x41c0, 0x0107, 0xffff },
};

OamEntry s_coin_blocks_sprite2[1] = {
    { 0x80f0, 0x41fc, 0x000f, 0xffff },
};
OamEntry s_coin_blocks_sprite1[1] = {
    { 0x80f0, 0x41fc, 0x000e, 0xffff },
};
OamEntry s_coin_blocks_sprite0[1] = {
    { 0x80f0, 0x81f8, 0x0008, 0xffff },
};
