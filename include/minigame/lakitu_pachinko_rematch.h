#ifndef DSCMGPACHINKO2_C_H
#define DSCMGPACHINKO2_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgPachinko2_Ball {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 px;
    s32 py;
    s32 prevX;
    s32 prevY;      
    s32 speed;
    s32 gravity;    

    s32 sound;
    s32 prevDist;
    u16 rotation;   

    s16 spin;
    u16 angle;      

    u16 timer;      
    u8 active;
    u8 state;
    u8 visible;
    u8 spawnClear;
    u8 sprite;
    u8 animStep;
    u8 facingRight;
    u8 pad_3f;
};
typedef char
    dScMgPachinko2_Ball_size_must_be_0x40[sizeof(struct dScMgPachinko2_Ball) == 0x40 ? 1 : -1];

struct dScMgPachinko2_Paddle {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 speed;
    s32 spawnClear[2];
    s32 homeX;
    s32 homeY;
    s32 savedVx;
    s32 savedVy;
    s32 sound;
    u16 angle;      

    u16 timer;
    u8 active;
    u8 visible;
    u8 state;
    u8 savedState;
    u8 dir;
    u8 ballsHeld;
    u8 swing;
    u8 step;
    u8 hits;
    u8 flip;
    u8 pad_3e[0x2];
};

struct dScMgPachinko2_HitFx {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 timer;
    u8 pad_12[0x2];
    u8 visible;
    u8 frame;
    u8 active;
    u8 pad_17;
};

struct dScMgPachinko2_ScorePop {
    s32 x;
    s32 y;
    s32 vy;
    s32 unusedWord;
    u16 life;
    u8 pad_12[0x2];
    u8 active;
    u8 visible;
    u8 score;   

    u8 settled; 
};

struct dScMgPachinko2_Cup {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy; 
    u16 timer;
    u8 pad_12[0x2];
    u8 active;
    u8 state;
    u8 phase;
    u8 frame;
    u8 animStep;
    u8 visible;
    u8 dir;
    u8 armed;
    u8 hops;
    u8 lastMove;
    u8 repeats;
    u8 pad_1f;
};

typedef char
    dScMgPachinko2_Paddle_size_must_be_0x40[sizeof(struct dScMgPachinko2_Paddle) == 0x40 ? 1 : -1];
typedef char
    dScMgPachinko2_HitFx_size_must_be_0x18[sizeof(struct dScMgPachinko2_HitFx) == 0x18 ? 1 : -1];
typedef char
    dScMgPachinko2_ScorePop_size_must_be_0x18[sizeof(struct dScMgPachinko2_ScorePop) == 0x18 ? 1
                                                                                             : -1];
typedef char
    dScMgPachinko2_Cup_size_must_be_0x20[sizeof(struct dScMgPachinko2_Cup) == 0x20 ? 1 : -1];

struct dScMgPachinko2_c : dScMgBase_c {
    virtual ~dScMgPachinko2_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void CupSlot_DrawAll();
    void CupSlot_ResetAll();
    void Cup_PickTarget(int k);
    void Cup_StateDecide(int k);
    void Cup_StateHopRight(int k);
    void Cup_StateHopLeft(int k);
    void Cup_StateWait(int k);
    void Cup_StateInit(int k);
    void Cup_DrawAll();
    void Cup_ShowAll();
    void Cup_HideAll();

    void ChooseLaneConfig();
    void DrawScore();
    void DrawTopRecord();
    void StartRoundEnd(int a);
    void CheckRoundOver();
    void Paddle_SpawnForLanes();
    void CheckCountdownEnd();
    void DrawCountdown();
    void UpdateCountdown();
    void ClearAimLine();
    void PlotSubBg2Pixels(int a1, int a2, int a3);
    void DrawAimLine();
    void StartCountdown();
    void UpdateNextBall();
    void ResetRound();

    void Popup_DrawAll();
    void Popup_UpdateAll();
    void Popup_Spawn(int r1, int r2, int r3);
    void Spark_DrawAll();
    void Spark_UpdateAll();
    void Spark_Spawn(int a2, int a3);

    void Paddle_DrawAll();
    void Paddle_HideAll();
    void Paddle_Stop(int idx);
    void Paddle_CheckBallHits(int idx);
    void Paddle_UpdateAll();
    void Paddle_ClearAll();
    void Paddle_StateFlyAway(int i);
    void Paddle_StateDropBalls(int i);
    void Paddle_StateGather(int i);
    void Paddle_StateRiseHome(int i);
    void Paddle_StateSwing(int i);
    void Paddle_StateFallToGround(int i);
    void Paddle_StateKnockedDown(int i);
    void Paddle_Hit(int i);
    void Paddle_StatePause(int i);
    void Paddle_StateCross(int i);
    void Paddle_StateWeave(int i);
    void Paddle_StateOrbit(int i);
    void Paddle_StateBoxLoop(int i);
    void Paddle_StateSweep(int i);
    void Paddle_StateDescend(int i);
    void Paddle_StateSpawn(int i);

    void Ball_HitAt(int x, int z, int d);
    void Ball_Bounce(int i);
    void Ball_ClearAll();
    void Ball_DrawAll();
    void Ball_UpdateAll();
    void Ball_StateWaitGrab(int i);
    void Ball_StateAim(int i);
    void Ball_StateFlying(int i);
    void Ball_StateTumble(int i);
    void Ball_StateHop(int i);
    void Ball_StateWalkOff(int i);
    void Ball_StateRemove(int i);
    void Ball_StateScored(int i);

    dScMgPachinko2_Ball mBalls[0x30];
    dScMgPachinko2_Paddle mPaddles[3];
    dScMgPachinko2_HitFx mHitFx[0x10];
    dScMgPachinko2_ScorePop mScorePops[0x10];
    dScMgPachinko2_Cup mCups[2];
    s32 mPhase;
    s32 mGuideStep;
    s32 mLaneConfig;
    u16 mNextBallDelay;
    u16 mEndTimer;
    u16 mBallDealt;
    u16 mUnusedTimer;
    u16 mCountdown;
    u8 mHeldBall;
    u8 mResult;
    u8 mCountdownArmed;
    u8 mCountdownTick;
    u8 mCountdownShown;
    u8 pad_567b;
};

typedef char
    dScMgPachinko2_c_size_must_be_0x567c[sizeof(struct dScMgPachinko2_c) == 0x567c ? 1 : -1];

#endif
