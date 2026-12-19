#ifndef DSCMGMEMORY_C_H
#define DSCMGMEMORY_C_H

#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"

struct dMgMemoryCard_c {
    s32 x;
    s32 y;
    s32 speed;
    s16 angle;
    u16 animTimer;
    u8 value;
    u8 unusedFlag;
    u8 visible;
    u8 active;
    u8 state;
    u8 frame;
    u8 flyAwayStarted;
    u8 pad_17;
};

struct dMgMemoryPlayer_c {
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

struct dMgMemoryCursor_c {
    s32 x;
    s32 y;
    u16 blinkTimer;
    u8 pad_0a[2];
    u8 visible;
    u8 frame;
    u8 enabled;
    u8 pad_0f;
};

typedef char dMgMemoryCard_c_size_must_be_0x18[sizeof(dMgMemoryCard_c) == 0x18 ? 1 : -1];
typedef char dMgMemoryPlayer_c_size_must_be_0x14[sizeof(dMgMemoryPlayer_c) == 0x14 ? 1 : -1];
typedef char dMgMemoryCursor_c_size_must_be_0x10[sizeof(dMgMemoryCursor_c) == 0x10 ? 1 : -1];

struct dScMgMemory_c : dScMgSingle3DBase_c {
    virtual ~dScMgMemory_c();

    s32 InitResources();
    s32 Behavior();
    s32 Render();
    virtual void StartRound(int arg);
    virtual int CanEndState(int mode);
    virtual void OnDealDone();

    enum SceneState { STATE_SETUP = 0, STATE_PLAY, STATE_JUDGE_PAIRS, STATE_RESULT, STATE_EXIT };

    enum PlayerState { PLAYER_DROP = 0, PLAYER_MOVE, PLAYER_WAIT };

    enum RoundState {
        ROUND_START = 0,
        ROUND_DEAL_EASY,
        ROUND_DEAL_NORMAL,
        ROUND_DEAL_HARD,
        ROUND_WAIT_DEAL,
        ROUND_REVEAL
    };

    enum ResultState { RESULT_WAIT = 0, RESULT_REWARD, RESULT_TURN_CARDS, RESULT_FINISH };

    void DrawMessage();
    void DrawCursor();
    void UpdateCursor();
    void ShowCursor();
    void HideCursor();

    void PlayerWait(int player);
    void PlayerMove(int player);
    void PlayerDrop(int player);
    void InitPlayers();

    void CheckFinished();
    void JudgePair();
    void DrawCards();
    void UpdateCards();

    void CardFlyAway(int card);
    void CardFlipDown(int card);
    void CardWait(int card);
    void CardFlipUp(int card);
    void CardSelect(int card);
    void CardIdle(int card);
    void CardMove(int card);

    void ResultTurnCards();
    void ResultReward();
    void ResultWait();
    void ResultFinish();

    void RoundReveal();
    void RoundWaitDeal();
    void RoundDealHard();
    void RoundDealNormal();
    void RoundDealEasy();
    void RoundStart();

    void ShuffleCards();
    void ResetGame();
    void StateExit();
    void StateResult();
    void StateJudge();
    void StatePlay();
    void StateSetup();
    void SetupDifficulty();

    Dealer mDealer;
    static const int CARD_NUM = 12;
    dMgMemoryCard_c mCards[CARD_NUM];
    dMgMemoryPlayer_c mPlayers[3];
    dMgMemoryCursor_c mCursor;
    s32 mState;
    s32 mSubstate;
    u8 pad_531c[4];
    u16 mRoundTimer;
    u16 mCardTimer;
    u16 mResultTimer;
    s16 mDealSignals;
    s16 mCardsDealt;
    u16 mTargetPairs;
    u8 mSelectedValues[2];
    u8 mSelectedCards[2];
    static const int VALUE_NUM = 7;
    u8 mValueCounts[VALUE_NUM];
    u8 mPairsFound;
    u8 mSelectedCount;
    u8 mUnusedCount;
    u8 mMisses;
    u8 mMaxMisses;
    u8 mDifficulty;
    u8 mMessageVisible;
    u8 mInputSeen;
    u8 pad_533f;
};

typedef char dScMgMemory_c_size_must_be_0x5340[sizeof(dScMgMemory_c) == 0x5340 ? 1 : -1];

#endif
