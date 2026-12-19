#ifndef DSCMGBSC_C_H
#define DSCMGBSC_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dScMgBSC_c : dScMgSingle3DBase_c {
    virtual ~dScMgBSC_c()
    { }

    virtual s32 init_resources();
    virtual s32 behavior();
    virtual s32 render();

    virtual void start_round(int mode);
    virtual s32 can_end_state(int mode);
    virtual void on_deal_done();

    enum MachineState {
        STEP_DEAL_CARDS = 0,
        STEP_WAIT_DEAL,
        STEP_CHOOSE_CARD,
        STEP_MOVE_CARDS,
        STEP_WAIT_MOVE,
        STEP_REVEAL_CARDS,
        STEP_JUDGE_CARDS,
        STEP_WIN_REACTION,
        STEP_LOSE_REACTION,
        STEP_WAIT_WIN,
        STEP_WAIT_LOSE,
        STEP_RETURN_CARDS,
        STEP_WAIT_COINS,
        STEP_WAIT_RESULT
    };

    void state_deal_cards();
    void state_wait_deal();
    void state_choose_card();
    void state_move_cards();
    void state_wait_move();
    void state_reveal_cards();
    void state_judge_cards();
    void state_table_reaction();
    void state_wait_table();
    void state_return_cards();
    void state_done();

    CardDealer m_dealer;
    FxVec2 m_card_pos[2];
    s32 m_state;
    s32 m_state_timer;
    s32 m_chosen_card;
    s32 m_other_card;
    s16 m_cards_dealt;
    u8 m_card_value[2];
    u8 m_card_frame[2];
    u8 m_reveal_tick;
    u8 pad_51cf[1];
};

typedef char DScMgBSCCSizeMustBe0x51d0[sizeof(dScMgBSC_c) == 0x51d0 ? 1 : -1];

#endif
