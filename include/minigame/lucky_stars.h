#ifndef DSCMGBSC_C_H
#define DSCMGBSC_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dScMgBSC_c : dScMgSingle3DBase_c {
    virtual ~dScMgBSC_c() {}

    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();

    virtual void StartRound(int mode);
    virtual s32 CanEndState(int mode);
    virtual void OnDealDone();

    enum State {
        STATE_DEAL_CARDS = 0,
        STATE_WAIT_DEAL,
        STATE_CHOOSE_CARD,
        STATE_MOVE_CARDS,
        STATE_WAIT_MOVE,
        STATE_REVEAL_CARDS,
        STATE_JUDGE_CARDS,
        STATE_WIN_REACTION,
        STATE_LOSE_REACTION,
        STATE_WAIT_WIN,
        STATE_WAIT_LOSE,
        STATE_RETURN_CARDS,
        STATE_WAIT_COINS,
        STATE_WAIT_RESULT
    };

    void StateDealCards();
    void StateWaitDeal();
    void StateChooseCard();
    void StateMoveCards();
    void StateWaitMove();
    void StateRevealCards();
    void StateJudgeCards();
    void StateTableReaction();
    void StateWaitTable();
    void StateReturnCards();
    void StateDone();

    Dealer mDealer;
    Vector2 mCardPos[2];
    s32 mState;
    s32 mStateTimer;
    s32 mChosenCard;
    s32 mOtherCard;
    s16 mCardsDealt;
    u8 mCardValue[2];
    u8 mCardFrame[2];
    u8 mRevealTick;
    u8 pad_51cf[1];
};

typedef char dScMgBSC_c_size_must_be_0x51d0[sizeof(dScMgBSC_c) == 0x51d0 ? 1 : -1];

#endif
