#define MGCOINS_POOL            20
#define MGCOINS_BET_CAP         5
#define MGCOINS_STATUS_LOSE     2
#define MGCOINS_STATUS_PAYOUT   3
#define MGCOINS_STATUS_REFUND   4
#define MGCOINS_WAIT_SHORT      0x10
#define MGCOINS_WAIT_ONE_SECOND 0x3c
#define MGCOINS_WAIT_REFUND     0x1e
#define MGCOINS_WAIT_PAYOUT     0x18
#define MGCOINS_TOUCH_W         0x40
#define MGCOINS_TOUCH_H         0x50
#define MGCOINS_DELTA_PLUS_SPRITE 13
#define MGCOINS_DELTA_MINUS_SPRITE 14
#define MGCOINS_DELTA_PLUS_COLOR 0x14
#define MGCOINS_DELTA_MINUS_COLOR 0x28
#define MGCOINS_DELTA_ICON_X    0x6e
#define MGCOINS_DELTA_SIGN_X    0x80
#define MGCOINS_DELTA_NUMBER_X  0x92
#define MGCOINS_DELTA_Y         0x60
#define MGCOINS_BUTTON_BLINK_BIT 0x10
#define MGCOINS_BUTTON_X        0x14
#define MGCOINS_BUTTON_Y        0x30
#define MGCOINS_LANE_WIDTH      16
#define MGCOINS_LANE_CENTER     8
#define MGCOINS_SPRITE_HALF     0x10
#define MGCOINS_WAIT_LAST_RETURN 0xc
#define MGCOINS_PAYOUT_STEP     8
#define MGCOINS_PAYOUT_COLUMNS  5
#define MGCOINS_CENTER_X        0x80
#define MGCOINS_SCORING_CREDITS 2
#define MGCOINS_SPRITE_DELAY    20

#include "base_types.h"
#include "minigame/minigame_number.h"
#include "game/player/player_controls.h"
#include "minigame/minigame_scene_base.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_ids.h"

struct Sprite;
typedef void (Sprite::*sprite_fn)();
struct Sprite {
    Sprite();
    ~Sprite();

    void Reset();
    void Update();
    void Draw();
    void hide();
    void launch(Vector2*);
    void send_off();
    void spend();
    void Return();
    void place_payout(Vector2*);

    void move();
    void move_then_bank();
    void move_then_rise();
    void Rise();
    void move_then_rise_spent();
    void rise_spent();
    void move_then_refund();
    void fly_to_counter();

    sprite_fn m_state;
    Vector2 m_pos;
    Vector2 m_target;
    Vector2 m_step;
    s16 m_delay;
    u8 m_visible;
};

typedef char SpriteSizeMustBe0x24[sizeof(Sprite) == 0x24 ? 1 : -1];

extern "C" {
extern int get_game_language(void);
extern void hud_render_sprite(OamAttr* a0, int a1, int a2, int a3, int a4);

extern void mg_gain_credits(int c);
extern void mg_lose_credits(int x);
extern void mg_draw_credits_icon(int a, int b, int c, int d);
extern int mg_get_top_screen_y_offset(void);
extern int mg_get_scoring_mode(void);
extern void mg_submit_score(int score);
extern void mg_render_sub_sprite_mtx(OamAttr* a, int b, int c, struct Matrix2x2* d);
extern void mg_draw_big_number(int a, int b, int c, int d, int e, int f, int g);

#pragma define_section coinframes ".rodata"                                                                  \
                                  ".rodata"                                                                  \
                                  ".rodata" far_data
#pragma section coinframes begin
int s_mg_coin_rise_frames = 20;
#pragma section coinframes end
int s_mg_coins_bet_cap = MGCOINS_BET_CAP;
int g_mg_coins_show_delta = 1;
extern OamAttr* s_mg_coins_button_sprites_english[];
extern OamAttr* s_mg_coins_button_sprites_spanish[];
extern OamAttr* s_mg_coins_button_sprites_french[];
extern OamAttr* s_mg_coins_button_sprites_german[];
extern OamAttr* s_mg_coins_button_sprites_italian[];
OamAttr** s_mg_coins_button_sprites[] = {
    s_mg_coins_button_sprites_english, s_mg_coins_button_sprites_spanish, s_mg_coins_button_sprites_french,
    s_mg_coins_button_sprites_german,  s_mg_coins_button_sprites_italian,
};
extern OamAttr* s_mg_text_sprites_english[];
extern OamAttr* s_mg_text_sprites_spanish[];
extern OamAttr* s_mg_text_sprites_french[];
extern OamAttr* s_mg_text_sprites_german[];
extern OamAttr* s_mg_text_sprites_italian[];
OamAttr** s_mg_coins_delta_sprites[] = {
    s_mg_text_sprites_english, s_mg_text_sprites_spanish, s_mg_text_sprites_french,
    s_mg_text_sprites_german,  s_mg_text_sprites_italian,
};
short g_mg_coins_status;
int s_mg_coins_delta;
int s_mg_coins_bet_placed;
int s_mg_coins_sound_pending;
int s_mg_coins_last_lost_alt;
int s_mg_coins_payout_left;
int s_mg_coins_to_step;
int s_mg_coins_index;
int s_mg_coins_wait;
int s_mg_coins_last_returned;
int s_mg_coins_last_spent;
int s_mg_coins_launch_pending;
int s_mg_coins_last_lost;
int g_mg_coins_in_play;
int s_mg_coins_slow_launches;
void (*s_mg_coins_step)();
int s_mg_coins_delta_shown;

extern unsigned char s_mg_coins_visible[];
extern int g_global_timer;
}
extern void mg_coins_step_payout_finish(void);
extern void mg_coins_step_payout_next(void);
extern void mg_coins_step_payout_layout(void);
extern void mg_coins_step_spend_hold(void);
extern void mg_coins_step_spend(void);
extern void mg_coins_step_hold_then_finish(void);
extern void mg_coins_step_lose_one_more(void);
extern void mg_coins_step_lose(void);
extern void mg_coins_step_refund(void);
extern void mg_coins_step_launch_quick(void);
extern void mg_coins_step_launch(void);
extern void mg_coins_add_bet_coin(void);
extern void mg_coins_draw_delta(int arg);

Sprite s_mg_coins[0x14];

void mg_coins_reset(void)
{
    int i;
    for (i = 0; i < MGCOINS_POOL; i++)
        s_mg_coins[i].Reset();
    s_mg_coins_index = 0;
    g_mg_coins_in_play = 0;
    s_mg_coins_bet_cap = MGCOINS_BET_CAP;
    s_mg_coins_to_step = 0;
    s_mg_coins_payout_left = 0;
    s_mg_coins_wait = 0;
    g_mg_coins_status = 0;
    s_mg_coins_bet_placed = 0;
    s_mg_coins_launch_pending = 0;
    s_mg_coins_sound_pending = 0;
    s_mg_coins_delta = 0;
    s_mg_coins_delta_shown = 0;
    g_mg_coins_show_delta = 0;
    s_mg_coins_step = 0;
}

void mg_coins_update(void)
{
    int i;
    Sprite* p;

    if (s_mg_coins_bet_placed == 0 && g_mg_coins_in_play != 0) {
        int idx = g_active_player_slot;
        int flag = g_touch_info[idx].held != 0 && g_touch_info[idx].edge != 0;
        if (flag) {
            int a = g_touch_info[idx].x;
            int b = g_touch_info[idx].y;
            if (a < MGCOINS_TOUCH_W && b < MGCOINS_TOUCH_H) {
                mg_coins_add_bet_coin();
            }
        }
    }

    p = s_mg_coins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        p->Update();
        p++;
    }

    if (s_mg_coins_step != 0) {
        s_mg_coins_step();
    }
}

void mg_coins_draw_delta(int arg)
{
    int absv;
    int r4;
    OamAttr* gfx;

    if (arg < 0)
        absv = -arg;
    else
        absv = arg;

    if (arg >= 0) {
        int idx = get_game_language();
        r4 = MGCOINS_DELTA_PLUS_COLOR;
        gfx = s_mg_coins_delta_sprites[idx][MGCOINS_DELTA_PLUS_SPRITE];
    } else {
        int idx = get_game_language();
        r4 = MGCOINS_DELTA_MINUS_COLOR;
        gfx = s_mg_coins_delta_sprites[idx][MGCOINS_DELTA_MINUS_SPRITE];
    }

    mg_draw_credits_icon(MGCOINS_DELTA_ICON_X, MGCOINS_DELTA_Y, 0, -1);
    mg_render_sub_sprite_mtx(gfx, MGCOINS_DELTA_SIGN_X, MGCOINS_DELTA_Y, 0);
    mg_draw_big_number(MGCOINS_DELTA_NUMBER_X, MGCOINS_DELTA_Y, absv, 0, -1, MG_BIGNUM_START, r4);
}

void mg_coins_draw(void)
{
    int i;
    Sprite* p;
    if (s_mg_coins_bet_placed == 0 && g_mg_coins_in_play != 0) {
        if (g_global_timer & MGCOINS_BUTTON_BLINK_BIT) {
            hud_render_sprite(
                    s_mg_coins_button_sprites[get_game_language()][0],
                    MGCOINS_BUTTON_X,
                    MGCOINS_BUTTON_Y,
                    -1,
                    -1
            );
        } else {
            hud_render_sprite(
                    s_mg_coins_button_sprites[get_game_language()][1],
                    MGCOINS_BUTTON_X,
                    MGCOINS_BUTTON_Y,
                    -1,
                    -1
            );
        }
        hud_render_sprite(
                s_mg_coins_button_sprites[get_game_language()][2], MGCOINS_BUTTON_X, MGCOINS_BUTTON_Y, -1, -1
        );
    }
    if (s_mg_coins_delta_shown != 0) {
        mg_coins_draw_delta(s_mg_coins_delta);
    }
    for (p = s_mg_coins, i = 0; i < MGCOINS_POOL; i++) {
        p->Draw();
        p++;
    }
}

void mg_coins_place_bet(int n)
{
    dScMgBase_c* p;
    int v;
    if (s_mg_coins_bet_placed != 0)
        return;
    p = g_mg_scene;
    v = p ? p->m_credits : 0;
    if (n <= v)
        v = n;
    g_mg_coins_in_play += v;
    s_mg_coins_step = mg_coins_step_launch;
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_AUTOBET);
    s_mg_coins_bet_placed = 1;
}

void mg_coins_raise_bet(int c)
{
    s_mg_coins_bet_cap = MGCOINS_BET_CAP;
    approach_linear(g_mg_coins_in_play, MGCOINS_BET_CAP, c);
    s_mg_coins_index = 0;
    s_mg_coins_slow_launches = c;
    s_mg_coins_launch_pending = 1;
    s_mg_coins_wait = 0;
    s_mg_coins_step = mg_coins_step_launch_quick;
}

void mg_coins_add_bet_coin(void)
{
    int x;
    if (g_mg_scene != 0) {
        x = g_mg_scene->m_credits;
    } else {
        x = 0;
    }
    if (x == 0) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        return;
    }
    if (s_mg_coins_bet_placed != 0 || g_mg_coins_in_play >= s_mg_coins_bet_cap) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        return;
    }
    if (s_mg_coins_launch_pending != 0) {
        return;
    }
    s_mg_coins_launch_pending = 1;
    approach_linear(g_mg_coins_in_play, s_mg_coins_bet_cap, 1);
    s_mg_coins_index = g_mg_coins_in_play - 1;
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_BET);
    s_mg_coins_step = mg_coins_step_launch_quick;
}

void mg_coins_step_launch(void)
{
    Vector2 in;
    int n;
    int idx;
    if (g_mg_coins_in_play <= s_mg_coins_index)
        return;
    if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
        return;
    n = -mg_get_top_screen_y_offset();
    idx = s_mg_coins_index;
    n = (n - MGCOINS_SPRITE_HALF) << 12;
    in.x = (idx * 16 + 8) << 12;
    in.y = n;
    s_mg_coins[idx].launch(&in);
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_AUTOBET);
    {
        int b = s_mg_coins_index;
        if (b == g_mg_coins_in_play - 1) {
            g_mg_coins_status = 1;
            s_mg_coins_step = 0;
            return;
        }
        s_mg_coins_index = b + 1;
        s_mg_coins_wait = MGCOINS_WAIT_PAYOUT;
    }
}

void mg_coins_step_launch_quick(void)
{
    Vector2 in_a;
    Vector2 in_b;
    if (g_mg_coins_in_play <= s_mg_coins_index)
        return;
    if (s_mg_coins_index < s_mg_coins_slow_launches) {
        if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
            return;
        {
            int v1 = (-mg_get_top_screen_y_offset() - MGCOINS_SPRITE_HALF) << 12;
            int v0 = (s_mg_coins_index * MGCOINS_LANE_WIDTH + MGCOINS_LANE_CENTER) << 12;
            in_a.x = v0;
            in_a.y = v1;
        }
        s_mg_coins[s_mg_coins_index].launch(&in_a);
        Sound::play_bank2_2_d(NCS_SE_MGM_COIN_AUTOBET);
        s_mg_coins_wait = MGCOINS_WAIT_PAYOUT;
        if (s_mg_coins_index == g_mg_coins_in_play - 1) {
            s_mg_coins_launch_pending = 0;
            g_mg_coins_status = 1;
            s_mg_coins_step = 0;
            return;
        }
        s_mg_coins_index = s_mg_coins_index + 1;
        return;
    }
    {
        int v1 = (-mg_get_top_screen_y_offset() - MGCOINS_SPRITE_HALF) << 12;
        int v0 = (s_mg_coins_index * MGCOINS_LANE_WIDTH + MGCOINS_LANE_CENTER) << 12;
        in_b.x = v0;
        in_b.y = v1;
        s_mg_coins[s_mg_coins_index].launch(&in_b);
    }
    s_mg_coins_launch_pending = 0;
    if (s_mg_coins_index == g_mg_coins_in_play - 1) {
        g_mg_coins_status = 1;
        s_mg_coins_step = 0;
        return;
    }
    s_mg_coins_index = s_mg_coins_index + 1;
}

void mg_coins_start_lose(void)
{
    g_mg_coins_status = MGCOINS_STATUS_LOSE;
    s_mg_coins_wait = 0;
    s_mg_coins_to_step = g_mg_coins_in_play;
    if (g_mg_coins_show_delta != 0) {
        s_mg_coins_delta = -g_mg_coins_in_play;
        s_mg_coins_delta_shown = 1;
    }
    s_mg_coins_sound_pending = 1;
    s_mg_coins_step = mg_coins_step_lose;
}

void mg_coins_start_spend(int x)
{
    int cond = g_mg_coins_show_delta;
    g_mg_coins_status = MGCOINS_STATUS_LOSE;
    s_mg_coins_wait = 0;
    s_mg_coins_to_step = x;
    if (cond != 0) {
        s_mg_coins_delta = -x;
        s_mg_coins_delta_shown = 1;
    }
    s_mg_coins_sound_pending = 1;
    s_mg_coins_step = mg_coins_step_spend;
}

void mg_coins_start_lose_one_more(void)
{
    g_mg_coins_status = MGCOINS_STATUS_LOSE;
    s_mg_coins_wait = 0;
    s_mg_coins_to_step = s_mg_coins_to_step + 1;
    s_mg_coins_sound_pending = 1;
    s_mg_coins_step = mg_coins_step_lose_one_more;
}

void mg_coins_start_refund(void)
{
    g_mg_coins_status = MGCOINS_STATUS_REFUND;
    s_mg_coins_wait = MGCOINS_WAIT_REFUND;
    s_mg_coins_to_step = g_mg_coins_in_play;
    s_mg_coins_step = mg_coins_step_refund;
}

void mg_coins_step_lose(void)
{
    if (s_mg_coins_to_step > 0) {
        if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
            return;
        s_mg_coins[s_mg_coins_index].send_off();
        if (s_mg_coins_sound_pending != 0) {
            int t = g_mg_scene ? g_mg_scene->m_credits : 0;
            if (t != 0)
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN);
            else
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN2);
            s_mg_coins_sound_pending = 0;
        }
        s_mg_coins_last_lost = s_mg_coins_index;
        approach_linear(s_mg_coins_index, 0, 1);
        if (approach_linear(s_mg_coins_to_step, 0, 1) == 0)
            s_mg_coins_wait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (s_mg_coins[s_mg_coins_last_lost].m_visible != 0)
        return;
    s_mg_coins_wait = MGCOINS_WAIT_ONE_SECOND;
    s_mg_coins_step = mg_coins_step_hold_then_finish;
}

void mg_coins_step_lose_one_more(void)
{
    if (s_mg_coins_to_step > 0) {
        if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
            return;
        s_mg_coins[s_mg_coins_index].send_off();
        if (s_mg_coins_sound_pending != 0) {
            int t = g_mg_scene ? g_mg_scene->m_credits : 0;
            if (t == 0 && s_mg_coins_index == 0)
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN2);
            else
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN);
            s_mg_coins_sound_pending = 0;
        }
        s_mg_coins_last_lost_alt = s_mg_coins_index;
        approach_linear(s_mg_coins_index, 0, 1);
        if (approach_linear(s_mg_coins_to_step, 0, 1) == 0)
            s_mg_coins_wait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (s_mg_coins[s_mg_coins_last_lost_alt].m_visible != 0)
        return;
    s_mg_coins_wait = MGCOINS_WAIT_ONE_SECOND;
    s_mg_coins_step = mg_coins_step_hold_then_finish;
}

void mg_coins_step_hold_then_finish(void)
{
    if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
        return;
    g_mg_coins_status = 1;
    s_mg_coins_step = 0;
}

void mg_coins_step_spend(void)
{
    if (s_mg_coins_to_step > 0 && (g_mg_scene ? g_mg_scene->m_credits : 0) != 0) {
        if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
            return;
        if (s_mg_coins_sound_pending != 0) {
            int t = g_mg_scene ? g_mg_scene->m_credits : 0;
            if (t <= s_mg_coins_to_step)
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN2);
            else
                Sound::play_bank2_2_d(NCS_SE_MGM_COIN_HYUN);
            s_mg_coins_sound_pending = 0;
        }
        s_mg_coins[s_mg_coins_index].spend();
        s_mg_coins_last_spent = s_mg_coins_index;
        if (approach_linear(s_mg_coins_index, MGCOINS_POOL, 1) != 0)
            s_mg_coins_index = 0;
        if (approach_linear(s_mg_coins_to_step, 0, 1) == 0)
            s_mg_coins_wait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (s_mg_coins[s_mg_coins_last_spent].m_visible != 0)
        return;
    s_mg_coins_wait = MGCOINS_WAIT_ONE_SECOND;
    s_mg_coins_step = mg_coins_step_spend_hold;
}

void mg_coins_step_spend_hold(void)
{
    if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
        return;
    g_mg_coins_status = 1;
    s_mg_coins_step = 0;
}

void mg_coins_step_refund()
{
    if (s_mg_coins_to_step > 0) {
        if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
            return;
        s_mg_coins[s_mg_coins_index].Return();
        s_mg_coins_last_returned = s_mg_coins_index;
        approach_linear(s_mg_coins_index, 0, 1);
        if (approach_linear(s_mg_coins_to_step, 0, 1) == 0) {
            s_mg_coins_wait = MGCOINS_WAIT_LAST_RETURN;
        }
        return;
    }
    if (s_mg_coins[s_mg_coins_last_returned].m_visible != 0)
        return;
    g_mg_coins_status = 1;
    s_mg_coins_step = 0;
}

void mg_coins_start_payout(int count)
{
    int i;
    int cond;
    Sprite* it = s_mg_coins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        it->hide();
        it++;
    }
    cond = g_mg_coins_show_delta;
    s_mg_coins_payout_left = count;
    s_mg_coins_wait = 0;
    g_mg_coins_status = MGCOINS_STATUS_PAYOUT;
    if (cond != 0) {
        s_mg_coins_delta = count;
        s_mg_coins_delta_shown = 1;
    }
    s_mg_coins_step = mg_coins_step_payout_layout;
}

void mg_coins_step_payout_layout(void)
{
    int step, idx, n, limit;
    int cx, rx;
    Vector2 sp;
    Sprite* e;
    int delay;
    if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
        return;
    step = MGCOINS_PAYOUT_STEP;
    n = s_mg_coins_payout_left;
    if (n > MGCOINS_POOL)
        limit = MGCOINS_POOL;
    else
        limit = n;
    if (n > MGCOINS_POOL)
        step >>= 1;
    idx = 0;
    if (limit > 0) {
        e = s_mg_coins;
        delay = idx;
        do {
            int row = idx / MGCOINS_PAYOUT_COLUMNS;
            int col = idx % MGCOINS_PAYOUT_COLUMNS;
            cx = col << 0x10;
            rx = -(row << 0x10);
            {
                int ret = -mg_get_top_screen_y_offset();
                sp.y = (ret - MGCOINS_SPRITE_HALF) << 12;
            }
            sp.x = FX32_CONST(96);
            {
                int c2 = s_mg_coins_payout_left;
                if (c2 < MGCOINS_PAYOUT_COLUMNS)
                    sp.x = (MGCOINS_CENTER_X - ((c2 - 1) << 3)) << 12;
            }
            sp.x = sp.x + cx;
            sp.y = sp.y + rx;
            e->place_payout(&sp);
            e->m_delay += delay;
            idx++;
            e++;
            delay += step;
        } while (idx < limit);
    }
    s_mg_coins_wait = 0;
    s_mg_coins_step = mg_coins_step_payout_next;
}

void mg_coins_step_payout_next(void)
{
    int step, i, idx, n, limit;
    Sprite* e;
    Vector2 sp;

    e = s_mg_coins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        if (e->m_visible != 0)
            return;
        e++;
    }

    n = s_mg_coins_payout_left;
    if (n > 0) {
        if (n > MGCOINS_POOL)
            limit = MGCOINS_POOL;
        else
            limit = n;
        step = MGCOINS_PAYOUT_STEP;
        if (n > MGCOINS_POOL)
            step >>= 1;
        idx = 0;
        if (limit > 0) {
            e = s_mg_coins;
            i = idx;
            do {
                int row = idx / MGCOINS_PAYOUT_COLUMNS;
                int col = idx % MGCOINS_PAYOUT_COLUMNS;
                int cx = col << 0x10;
                int rx = -(row << 0x10);
                int ret = -mg_get_top_screen_y_offset();
                sp.y = (ret - MGCOINS_SPRITE_HALF) << 12;
                sp.x = FX32_CONST(96);
                {
                    int c2 = s_mg_coins_payout_left;
                    if (c2 < MGCOINS_PAYOUT_COLUMNS) {
                        sp.x = (MGCOINS_CENTER_X - ((c2 - 1) << 3)) << 12;
                    }
                }
                sp.x = sp.x + cx;
                sp.y = sp.y + rx;
                e->place_payout(&sp);
                e->m_delay = i;
                idx++;
                e++;
                i += step;
            } while (idx < limit);
        }
        s_mg_coins_wait = 0;
        return;
    }
    s_mg_coins_wait = MGCOINS_WAIT_ONE_SECOND;
    s_mg_coins_step = mg_coins_step_payout_finish;
}

void mg_coins_step_payout_finish(void)
{
    if (approach_linear(s_mg_coins_wait, 0, 1) == 0)
        return;
    if (mg_get_scoring_mode() == MGCOINS_SCORING_CREDITS) {
        dScMgBase_c* p = g_mg_scene;
        mg_submit_score(p ? p->m_credits : 0);
    }
    s_mg_coins_wait = 0;
    g_mg_coins_status = 1;
    s_mg_coins_step = 0;
}

void Sprite::Reset()
{
    hide();
    m_delay = 0;
    m_state = &Sprite::move;
}

void Sprite::Update()
{
    (this->*m_state)();
}

void Sprite::Draw()
{
    if (m_visible == 0)
        return;
    mg_draw_credits_icon(m_pos.x >> 12, m_pos.y >> 12, -1, -1);
}

void Sprite::move()
{
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
}

void Sprite::move_then_bank()
{
    Vector2 out;
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
    out.set_diff(&m_target, &m_pos);
    if (out.x != 0)
        return;
    if (out.y != 0)
        return;
    mg_gain_credits(1);
    hide();
    m_state = &Sprite::move;
}

void Sprite::hide()
{
    m_visible = 0;
}

void Sprite::launch(Vector2* in)
{
    Vector2 loc0;
    Vector2 loc2;
    m_visible = 1;
    m_pos.x = FX32_CONST(12);
    m_pos.y = FX32_CONST(12);
    m_target.x = in->x;
    m_target.y = in->y;
    loc0.set_diff(&m_target, &m_pos);
    loc2.set_scaled(&loc0, FX32_CONST(0.0625));
    m_step.x = loc2.x;
    m_step.y = loc2.y;
    {
        int v = m_step.x;
        if (v < 0)
            v = -v;
        m_step.x = v;
    }
    {
        int v = m_step.y;
        if (v < 0)
            v = -v;
        m_step.y = v;
    }
    if (m_state != &Sprite::move_then_bank)
        mg_lose_credits(1);
    m_state = &Sprite::move;
}

void Sprite::send_off()
{
    Vector2 a;
    Vector2 b;
    m_target.x = FX32_CONST(128);
    a.set_diff(&m_target, &m_pos);
    b.set_scaled(&a, FX32_CONST(0.046875));
    m_step.x = b.x;
    m_step.y = b.y;
    {
        int x = m_step.x;
        if (x < 0)
            x = -x;
        m_step.x = x;
    }
    {
        int y = m_step.y;
        if (y < 0)
            y = -y;
        m_step.y = y;
    }
    m_delay = MGCOINS_SPRITE_DELAY;
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_LOST);
    m_state = &Sprite::move_then_rise;
}

void Sprite::move_then_rise()
{
    Vector2 v;
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
    v.set_diff(&m_target, &m_pos);
    if (v.x != 0)
        return;
    if (v.y == 0)
        m_state = &Sprite::Rise;
}

void Sprite::Rise()
{
    int g = s_mg_coin_rise_frames;
    int n = -((m_delay - (g >> 1)) << 12);
    m_pos.y += FX_MUL(n / g - FX32_CONST(0.375), FX32_CONST(4.0));
    if (approach_linear2(m_delay, 0, 1) == 0)
        return;
    approach_linear(g_mg_coins_in_play, 0, 1);
    Reset();
}

void Sprite::spend()
{
    Vector2 a;
    Vector2 b;
    mg_lose_credits(1);
    m_visible = 1;
    m_pos.x = FX32_CONST(12);
    m_pos.y = FX32_CONST(12);
    m_target.x = FX32_CONST(128);
    m_target.y = ((-mg_get_top_screen_y_offset()) - MGCOINS_SPRITE_HALF) << 12;
    a.set_diff(&m_target, &m_pos);
    b.set_scaled(&a, FX32_CONST(0.046875));
    m_step.x = b.x;
    m_step.y = b.y;
    {
        int x = m_step.x;
        if (x < 0)
            x = -x;
        m_step.x = x;
    }
    {
        int y = m_step.y;
        if (y < 0)
            y = -y;
        m_step.y = y;
    }
    m_delay = MGCOINS_SPRITE_DELAY;
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_LOST);
    m_state = &Sprite::move_then_rise_spent;
}

void Sprite::move_then_rise_spent()
{
    Vector2 v;
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
    v.set_diff(&m_target, &m_pos);
    if (v.x != 0)
        return;
    if (v.y == 0)
        m_state = &Sprite::rise_spent;
}

void Sprite::rise_spent()
{
    int g = s_mg_coin_rise_frames;
    int n = -((m_delay - (g >> 1)) << 12);
    m_pos.y += FX_MUL(n / g - FX32_CONST(0.375), FX32_CONST(4.0));
    if (approach_linear2(m_delay, 0, 1) == 0)
        return;
    approach_linear(g_mg_coins_in_play, 0, 1);
    Reset();
}

void Sprite::Return()
{
    Vector2 v1;
    Vector2 v2;
    int a, b;
    m_target.x = FX32_CONST(12);
    m_target.y = FX32_CONST(12);
    v1.set_diff(&m_target, &m_pos);
    v2.set_scaled(&v1, FX32_CONST(0.046875));
    m_step.x = v2.x;
    m_step.y = v2.y;
    a = m_step.x;
    if (a < 0)
        a = -a;
    m_step.x = a;
    b = m_step.y;
    if (b < 0)
        b = -b;
    m_step.y = b;
    m_state = &Sprite::move_then_refund;
}

void Sprite::move_then_refund()
{
    Vector2 v;
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
    v.set_diff(&m_target, &m_pos);
    if (v.x != 0)
        return;
    if (v.y != 0)
        return;
    approach_linear(g_mg_coins_in_play, 0, 1);
    mg_gain_credits(1);
    Reset();
}

void Sprite::place_payout(Vector2* in)
{
    Vector2 a;
    Vector2 b;
    m_pos.x = in->x;
    m_pos.y = in->y;
    m_delay = 0;
    m_visible = 1;
    m_target.x = FX32_CONST(12);
    m_target.y = FX32_CONST(12);
    a.set_diff(&m_target, &m_pos);
    b.set_scaled(&a, FX32_CONST(0.0625));
    m_step.x = b.x;
    m_step.y = b.y;
    {
        int x = m_step.x;
        if (x < 0)
            x = -x;
        m_step.x = x;
    }
    {
        int y = m_step.y;
        if (y < 0)
            y = -y;
        m_step.y = y;
    }
    m_state = &Sprite::fly_to_counter;
}

void Sprite::fly_to_counter()
{
    Vector2 t;
    if (approach_linear2(m_delay, 0, 1) == 0)
        return;
    approach_linear(m_pos.x, m_target.x, m_step.x);
    approach_linear(m_pos.y, m_target.y, m_step.y);
    t.set_diff(&m_target, &m_pos);
    if (t.x != 0)
        return;
    if (t.y != 0)
        return;
    if (approach_linear2(m_delay, 0, 1) == 0)
        return;
    Sound::play_bank2_2_d(NCS_SE_MGM_COIN_GET);
    mg_gain_credits(1);
    approach_linear(s_mg_coins_payout_left, 0, 1);
    Reset();
}

inline Sprite::~Sprite()
{ }

inline Sprite::Sprite()
{ }
