#ifndef DSCMGCOIN_C_H
#define DSCMGCOIN_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgCoin_Coin {
    s32 x;
    s32 y;
    s32 landY;
    s32 vy;
    u8 state;

    u8 placed;
    u8 visible;
    u8 value;

    u8 keepEmpty;
    u8 collected; 
    u8 bounces;
    u8 pad17;
};
typedef char dScMgCoin_Coin_size_must_be_0x18[sizeof(dScMgCoin_Coin) == 0x18 ? 1 : -1];

struct dScMgCoin_Score {
    u16 total;
    u16 shown;
    u16 tick;
    u8 pad06[5];
    u8 running;
};
typedef char dScMgCoin_Score_size_must_be_0x0c[sizeof(dScMgCoin_Score) == 0x0c ? 1 : -1];

struct dScMgCoin_Sparkle {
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
typedef char dScMgCoin_Sparkle_size_must_be_0x18[sizeof(dScMgCoin_Sparkle) == 0x18 ? 1 : -1];

struct dScMgCoin_Block {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 delay;
    u16 animTimer;
    u8 row;
    u8 state;
    u8 visible;
    u8 active;
    u8 animFrame;
    u8 hops;
    u8 stage;

    u8 coin;
};
typedef char dScMgCoin_Block_size_must_be_0x1c[sizeof(dScMgCoin_Block) == 0x1c ? 1 : -1];

struct dScMgCoin_Popup {
    s32 x;
    s32 y;
    u16 timer;
    u16 value;
    u8 live;
    u8 flag;
    u8 pad0e[2];
};
typedef char dScMgCoin_Popup_size_must_be_0x10[sizeof(dScMgCoin_Popup) == 0x10 ? 1 : -1];

struct dScMgCoin_Caption {
    s32 x;
    s32 y;
    u16 delay;
    u16 frameTime;
    u8 active;
    u8 state;
    u8 visible;
    u8 sprite;
    u8 frame;
    u8 pad11[3];
};
typedef char dScMgCoin_Caption_size_must_be_0x14[sizeof(dScMgCoin_Caption) == 0x14 ? 1 : -1];

struct dScMgCoin_Bouncer {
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
    u8 bouncesLeft;
    u8 stage;
    u8 pad1a[2];
};
typedef char dScMgCoin_Bouncer_size_must_be_0x1c[sizeof(dScMgCoin_Bouncer) == 0x1c ? 1 : -1];

struct dScMgCoin_c : dScMgBase_c {
    dScMgCoin_c();
    virtual ~dScMgCoin_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void Bag_Draw();
    void Bag_StateBounceDown(int i);
    void Bag_StateParked(int index);
    void Bag_StateRise(int index);
    void Bag_Release();
    void Bag_StateIdle(int);
    void Bag_Update();
    void Bag_Show();
    void Bag_Hide();
    void Caption_Finish();
    void Caption_Trigger();
    void Caption_Draw();
    void Caption_StateLoop(int index);
    void Caption_StateHidden(int index);
    void Caption_StateBlink(int index);
    void Caption_StateCountIn(int index);
    void Caption_StateDelay(int index);
    void Caption_Update();
    void Caption_Show();
    void Caption_Reset();
    void DrawResultPrompt();
    void DrawResultNumbers();
    void Popup_UpdateAll();
    void Popup_Spawn(int index);
    void Sparkle_DrawAll();
    void Sparkle_UpdateAll();
    void Sparkle_Burst(int coinIndex);
    void Popup_DrawAll();
    void DrawScorePlayer();
    void DrawScoreRival();
    void Score_Update();
    void DrawCoinValues();
    void Coin_StateSettled(int);
    void Coin_StateHop(int index);
    void Coin_StateWaitTouch(int idx);
    void Coin_UpdateAll();
    void LayOutCoins();
    void KickBlockUnderCoin(int id);
    void DrawBlocks();
    void Block_StateFallIn(int i);
    void Block_StateResting(int);
    void Block_StateDropOnCoin(int index);
    void Block_StateWander(int i);
    void Block_StateHopDown(int i);
    void Block_StateWaiting(int i);
    void Block_ClampToWalls(int idx);
    void Block_UpdateAll();
    void Block_Animate(int index);
    void SpawnBlocks();
    void ResetRound();
    void Phase_StateResult();
    void Phase_StateScoreDelay();
    void Phase_StateSettle();
    void Phase_StatePlay();
    void Phase_StateIntro();
    void Phase_StateIdle();

    static const int BLOCK_NUM = 40;
    dScMgCoin_Block mBlocks[BLOCK_NUM];
    static const int COIN_NUM = 24;
    dScMgCoin_Coin mCoins[COIN_NUM];
    u32 pad_4d00;
    u32 pad_4d04;
    dScMgCoin_Score mScore;
    dScMgCoin_Sparkle mSparkles[0x20];
    static const int POPUP_NUM = 24;
    dScMgCoin_Popup mPopups[POPUP_NUM];
    dScMgCoin_Caption mCaption[1];
    dScMgCoin_Bouncer mBouncer[1];
    s32 mSeed;
    s32 mPhase;
    s32 mCountdown;
    u32 pad_51d0;
    s32 mPlayerScore;
    u8 pad_51d8[0x2];
    u8 mWins;
    u8 mWonLast;
    u8 mUnusedMode;
    u8 pad_51dd;
    u8 mCaptionLatch;

    u8 mClearedAll;
};

typedef char dScMgCoin_c_size_must_be_0x51e0[sizeof(dScMgCoin_c) == 0x51e0 ? 1 : -1];

#endif
