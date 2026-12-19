#ifndef DSCMGCOIN_C_H
#define DSCMGCOIN_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgCoinCoin {
    s32 x;
    s32 y;
    s32 land_y;
    s32 vy;
    u8 state;

    u8 placed;
    u8 visible;
    u8 value;

    u8 keep_empty;
    u8 collected; 
    u8 bounces;
    u8 pad17;
};
typedef char DScMgCoinCoinSizeMustBe0x18[sizeof(DScMgCoinCoin) == 0x18 ? 1 : -1];

struct DScMgCoinScore {
    u16 total;
    u16 shown;
    u16 tick;
    u8 pad06[5];
    u8 running;
};
typedef char DScMgCoinScoreSizeMustBe0x0c[sizeof(DScMgCoinScore) == 0x0c ? 1 : -1];

struct DScMgCoinSparkle {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 life;
    u8 pad12[2];
    u8 active;
    u8 visible;
    u8 sprite;
    u8 pad17;
};
typedef char DScMgCoinSparkleSizeMustBe0x18[sizeof(DScMgCoinSparkle) == 0x18 ? 1 : -1];

struct DScMgCoinBlock {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 delay;
    u16 anim_timer;
    u8 row;
    u8 state;
    u8 visible;
    u8 active;
    u8 anim_frame;
    u8 hops;
    u8 stage;

    u8 coin;
};
typedef char DScMgCoinBlockSizeMustBe0x1c[sizeof(DScMgCoinBlock) == 0x1c ? 1 : -1];

struct DScMgCoinPopup {
    s32 x;
    s32 y;
    u16 timer;
    u16 value;
    u8 live;
    u8 flag;
    u8 pad0e[2];
};
typedef char DScMgCoinPopupSizeMustBe0x10[sizeof(DScMgCoinPopup) == 0x10 ? 1 : -1];

struct DScMgCoinCaption {
    s32 x;
    s32 y;
    u16 delay;
    u16 frame_time;
    u8 active;
    u8 state;
    u8 visible;
    u8 sprite;
    u8 frame;
    u8 pad11[3];
};
typedef char DScMgCoinCaptionSizeMustBe0x14[sizeof(DScMgCoinCaption) == 0x14 ? 1 : -1];

struct DScMgCoinBouncer {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 spin;
    u16 countdown;
    u8 active;
    u8 shown;
    u8 sprite;
    u8 state;
    u8 bounces_left;
    u8 stage;
    u8 pad1a[2];
};
typedef char DScMgCoinBouncerSizeMustBe0x1c[sizeof(DScMgCoinBouncer) == 0x1c ? 1 : -1];

struct dScMgCoin_c : dScMgBase_c {
    dScMgCoin_c();
    virtual ~dScMgCoin_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);

    void bag_draw();
    void bag_state_bounce_down(int i);
    void bag_state_parked(int index);
    void bag_state_rise(int index);
    void bag_release();
    void bag_state_idle(int);
    void bag_update();
    void bag_show();
    void bag_hide();
    void caption_finish();
    void caption_trigger();
    void caption_draw();
    void caption_state_loop(int index);
    void caption_state_hidden(int index);
    void caption_state_blink(int index);
    void caption_state_count_in(int index);
    void caption_state_delay(int index);
    void caption_update();
    void caption_show();
    void caption_reset();
    void draw_result_prompt();
    void draw_result_numbers();
    void popup_update_all();
    void popup_spawn(int index);
    void sparkle_draw_all();
    void sparkle_update_all();
    void sparkle_burst(int coin_index);
    void popup_draw_all();
    void draw_score_player();
    void draw_score_rival();
    void score_update();
    void draw_coin_values();
    void coin_state_settled(int);
    void coin_state_hop(int index);
    void coin_state_wait_touch(int idx);
    void coin_update_all();
    void lay_out_coins();
    void kick_block_under_coin(int id);
    void draw_blocks();
    void block_state_fall_in(int i);
    void block_state_resting(int);
    void block_state_drop_on_coin(int index);
    void block_state_wander(int i);
    void block_state_hop_down(int i);
    void block_state_waiting(int i);
    void block_clamp_to_walls(int idx);
    void block_update_all();
    void block_animate(int index);
    void spawn_blocks();
    void reset_round();
    void phase_state_result();
    void phase_state_score_delay();
    void phase_state_settle();
    void phase_state_play();
    void phase_state_intro();
    void phase_state_idle();

    static const int BLOCK_NUM = 40;
    DScMgCoinBlock m_blocks[BLOCK_NUM];
    static const int COIN_NUM = 24;
    DScMgCoinCoin m_coins[COIN_NUM];
    u32 pad_4d00;
    u32 pad_4d04;
    DScMgCoinScore m_score;
    DScMgCoinSparkle m_sparkles[0x20];
    static const int POPUP_NUM = 24;
    DScMgCoinPopup m_popups[POPUP_NUM];
    DScMgCoinCaption m_caption[1];
    DScMgCoinBouncer m_bouncer[1];
    s32 m_seed;
    s32 m_phase;
    s32 m_countdown;
    u32 pad_51d0;
    s32 m_player_score;
    u8 pad_51d8[0x2];
    u8 m_wins;
    u8 m_won_last;
    u8 m_unused_mode;
    u8 pad_51dd;
    u8 m_caption_latch;

    u8 m_cleared_all;
};

typedef char DScMgCoinCSizeMustBe0x51e0[sizeof(dScMgCoin_c) == 0x51e0 ? 1 : -1];

#endif
