#ifndef DSCMGMEMORY_C_H
#define DSCMGMEMORY_C_H

#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"

struct DMgMemoryCardC {
    s32 x;
    s32 y;
    s32 speed;
    s16 angle;
    u16 anim_timer;
    u8 value;
    u8 unused_flag;
    u8 visible;
    u8 active;
    u8 state;
    u8 frame;
    u8 fly_away_started;
    u8 pad_17;
};

struct DMgMemoryPlayerC {
    s32 x;
    s32 y;
    s32 speed;
    s16 angle;
    s16 delay;
    u8 active;
    u8 dropped;
    u8 state;
    u8 pad_13;
};

struct DMgMemoryCursorC {
    s32 x;
    s32 y;
    u16 blink_timer;
    u8 pad_0a[2];
    u8 visible;
    u8 frame;
    u8 enabled;
    u8 pad_0f;
};

typedef char DMgMemoryCardCSizeMustBe0x18[sizeof(DMgMemoryCardC) == 0x18 ? 1 : -1];
typedef char DMgMemoryPlayerCSizeMustBe0x14[sizeof(DMgMemoryPlayerC) == 0x14 ? 1 : -1];
typedef char DMgMemoryCursorCSizeMustBe0x10[sizeof(DMgMemoryCursorC) == 0x10 ? 1 : -1];

struct dScMgMemory_c : dScMgSingle3DBase_c {
    virtual ~dScMgMemory_c();

    s32 init_resources();
    s32 behavior();
    s32 render();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    virtual void on_deal_done();

    enum SceneMode {
        STATE_SETUP = 0,
        STEP_PLAY_ROUND,
        STATE_JUDGE_PAIRS,
        STATE_RESULT,
        STATE_EXIT
    };

    enum MatchPlayerState {
        PLAYER_DROP = 0,
        PLAYER_MOVE,
        PLAYER_WAIT
    };

    enum MatchRoundState {
        ROUND_STEP_START = 0,
        ROUND_STEP_DEAL_EASY,
        ROUND_STEP_DEAL_NORMAL,
        ROUND_STEP_DEAL_HARD,
        ROUND_STEP_WAIT_DEAL,
        ROUND_STEP_REVEAL
    };

    enum MatchResultState {
        RESULT_WAIT = 0,
        RESULT_REWARD,
        RESULT_TURN_CARDS,
        RESULT_FINISH
    };

    void draw_message();
    void draw_cursor();
    void update_cursor();
    void show_cursor();
    void hide_cursor();

    void player_wait(int player);
    void player_move(int player);
    void player_drop(int player);
    void init_players();

    void check_finished();
    void judge_pair();
    void draw_cards();
    void update_cards();

    void card_fly_away(int card);
    void card_flip_down(int card);
    void card_wait(int card);
    void card_flip_up(int card);
    void card_select(int card);
    void card_idle(int card);
    void card_move(int card);

    void result_turn_cards();
    void result_reward();
    void result_wait();
    void result_finish();

    void round_reveal();
    void round_wait_deal();
    void round_deal_hard();
    void round_deal_normal();
    void round_deal_easy();
    void round_start();

    void shuffle_cards();
    void reset_game();
    void state_exit();
    void run_result();
    void state_judge();
    void run_play();
    void state_setup();
    void setup_difficulty();

    CardDealer m_dealer;
    static const int CARD_NUM = 12;
    DMgMemoryCardC m_cards[CARD_NUM];
    DMgMemoryPlayerC m_players[3];
    DMgMemoryCursorC m_cursor;
    s32 m_state;
    s32 m_substate;
    u8 pad_531c[4];
    u16 m_round_timer;
    u16 m_card_timer;
    u16 m_result_timer;
    s16 m_deal_signals;
    s16 m_cards_dealt;
    u16 m_target_pairs;
    u8 m_selected_values[2];
    u8 m_selected_cards[2];
    static const int VALUE_NUM = 7;
    u8 m_value_counts[VALUE_NUM];
    u8 m_pairs_found;
    u8 m_selected_count;
    u8 m_unused_count;
    u8 m_misses;
    u8 m_max_misses;
    u8 m_difficulty;
    u8 m_message_visible;
    u8 m_input_seen;
    u8 pad_533f;
};

typedef char DScMgMemoryCSizeMustBe0x5340[sizeof(dScMgMemory_c) == 0x5340 ? 1 : -1];

#endif
