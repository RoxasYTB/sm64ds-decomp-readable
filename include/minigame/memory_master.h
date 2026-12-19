#ifndef DSCMGMEMORY2_C_H
#define DSCMGMEMORY2_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"

struct DMgMemory2CardC {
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

struct DMgMemory2PlayerC {
    s32 x;
    s32 y;
    s32 speed;
    s16 angle;

    u16 delay;
    u8 active;
    u8 dropped;
    u8 state;
    u8 pad_13;
};

struct DMgMemory2CursorC {
    s32 x;
    s32 y;
    u16 blink_timer;
    u8 pad_0a[2];
    u8 visible;
    u8 frame;
    u8 enabled;
    u8 pad_0f;
};

typedef char DMgMemory2CardCSizeMustBe0x18[sizeof(DMgMemory2CardC) == 0x18 ? 1 : -1];
typedef char DMgMemory2PlayerCSizeMustBe0x14[sizeof(DMgMemory2PlayerC) == 0x14 ? 1 : -1];
typedef char DMgMemory2CursorCSizeMustBe0x10[sizeof(DMgMemory2CursorC) == 0x10 ? 1 : -1];

struct dScMgMemory2_c : dScMgSingle3DBase_c {
    virtual ~dScMgMemory2_c();

    s32 init_resources();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    virtual void on_deal_done();
    s32 behavior();
    s32 render();

    enum SceneMode {
        STATE_SETUP = 0,
        STEP_PLAY_ROUND,
        STATE_JUDGE_PAIRS,
        STATE_RESULT,
        STATE_EXIT
    };

    enum MemoryFlipState {
        CARD_MOVE = 0,
        CARD_IDLE,
        CARD_SELECT,
        CARD_FLIP_UP,
        CARD_WAIT,
        CARD_FLIP_DOWN,
        CARD_FLY_AWAY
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
        ROUND_STEP_DEAL_FOURTH,
        ROUND_STEP_SHOW_CARDS,
        ROUND_STEP_HIDE_CARDS,
        ROUND_STEP_READY_CARDS,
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

    void result_finish();
    void result_turn_cards();
    void result_reward();
    void result_wait();

    void round_reveal();
    void round_wait_deal();
    void round_ready_cards();
    void round_hide_cards();
    void round_show_cards();
    void round_deal_fourth();
    void round_deal_hard();
    void round_deal_normal();
    void round_deal_easy();
    void round_start();

    void shuffle_cards();
    void choose_preview_cards();
    void reset_game();
    void state_exit();
    void run_result();
    void state_judge();
    void run_play();
    void state_setup();
    void setup_difficulty();

    CardDealer m_dealer;
    static const int CARD_NUM = 20;
    DMgMemory2CardC m_cards[CARD_NUM];
    DMgMemory2PlayerC m_players[3];
    DMgMemory2CursorC m_cursor;
    s32 m_state;
    s32 m_substate;
    u8 pad_53dc[4];
    u16 m_round_timer;
    u16 m_card_timer;
    u16 m_result_timer;
    s16 m_deal_signals;
    s16 m_cards_dealt;
    u16 m_target_pairs;
    u16 m_preview_timer;
    u8 m_selected_values[2];
    u8 m_selected_cards[2];
    static const int VALUE_NUM = 11;
    u8 m_value_counts[VALUE_NUM];
    u8 m_preview_cards[8];
    u8 m_pairs_found;
    u8 m_selected_count;
    u8 m_unused_count;
    u8 m_misses;
    u8 m_max_misses;
    u8 m_difficulty;
    u8 m_message_visible;
    u8 m_input_seen;
    u8 pad_540d[3];
};

typedef char DScMgMemory2CSizeMustBe0x5410[sizeof(dScMgMemory2_c) == 0x5410 ? 1 : -1];

#endif
