#ifndef DSCMGMCARLO_C_H
#define DSCMGMCARLO_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgMCarloCardObj_c {
    dMgMCarloCardObj_c();
    ~dMgMCarloCardObj_c();

    virtual void render();
    virtual void refresh_frame(int event);

    int hit_test();
    int is_pair_with(dMgMCarloCardObj_c* other);
    void flip_away(int n);
    void deal_in(int slot);
    void init(int n);

    dMgMCarloCardObj_c* m_prev;
    dMgMCarloCardObj_c* m_next;
    FxVec2 m_pos;
    FxVec2 m_target;
    FxVec2 m_step;
    s32 m_lift;
    s16 m_deal_delay;
    s16 m_slot;
    u8 m_face;
    u8 m_state;
    u8 m_visible;
    u8 pad_2f;
};

typedef char DMgMCarloCardObjCSizeMustBe0x30[sizeof(dMgMCarloCardObj_c) == 0x30 ? 1 : -1];

struct dScMgMCarlo_c : dScMgSingle3DBase_c {
    enum MatchRoundState {
        STEP_START_PROMPT = 1,
        STEP_INITIAL_DEAL,
        STEP_PLAY_ROUND,
        STEP_FREE_GFX,
        STEP_WAIT_DEALER,
        STEP_HIDE_CARDS,
        STEP_FLIP_CARDS,
        STEP_EXIT_DELAY
    };

    virtual ~dScMgMCarlo_c()
    { }

    s32 init_resources();
    s32 render();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    s32 behavior();

    static void update_board();
    static void flip_dealt_cards();
    static int draw_card_value();
    static int board_ready();
    static int board_busy();
    static int has_removable_pair();
    static void setup_board(dMgMCarloCardObj_c* cards);
    void render_hud();

    CardDealer m_dealer;
    dMgMCarloCardObj_c m_array[0x50];
    s16 m_round_state;
    s16 m_round_timer;
    u8 pad_60ac[0x2];
    s16 m_round_progress;
};

typedef char DScMgMCarloCSizeMustBe0x60b0[sizeof(dScMgMCarlo_c) == 0x60b0 ? 1 : -1];

#endif
