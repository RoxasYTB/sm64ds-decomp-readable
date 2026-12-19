#ifndef DSCMGPACHINKO_C_H
#define DSCMGPACHINKO_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgPachinko_ball {
    s32 x;
    s32 y;
    s32 velX;           
    s32 velY;           
    s32 offX;           
    s32 offY;
    s32 spinRadius;     
    s32 sound;          
    s32 scale;          
    u16 rotation;       

    u16 angle;
    u16 timer;          

    u8  pad2a[0x2];
    u8  active;
    u8 visible;         

    u8  pad2e;
    u8  state;
    u8 started;         
    u8 driftDir;        

    u8 pad32;
    u8 sprite;          
    u8 target;
    u8 fallPlayed;      
    u8 level;           
    u8  pad37;
};

typedef char dScMgPachinko_ball_size_must_be_0x38[sizeof(struct dScMgPachinko_ball) == 0x38 ? 1 : -1];

struct dScMgPachinko_shot {
    s32 x;
    s32 y;
    s32 velX;
    s32 velY;
    s32 offX;
    s32 offY;
    s32 prevX;
    s32 prevY;
    s32 speed;
    s32 gravity;        

    s32 sound;
    s32 dist;
    u16 angle;
    u16 timer;
    u8  active;
    u8  state;
    u8 visible;         

    u8 combo;           
};

typedef char dScMgPachinko_shot_size_must_be_0x38[sizeof(struct dScMgPachinko_shot) == 0x38 ? 1 : -1];

struct dScMgPachinko_popup {
    s32 x;
    s32 y;
    u16 points;         
    u16 timer;          
};

struct dScMgPachinko_row {
    s32 x;
    s32 y;
    u8  pad08[0x8];
    u16 angle;
    s16 unusedAngleStep;
    u8  active;
    u8  visible;
    u8  dir;
    u8  pad17;
};

struct dScMgPachinko_pipe {
    s32 x;              

    s32 y;
    s32 vel;
    s32 velY;           

    u16 timer;
    u8  pad12;
    u8 state;           

    u8 phase;           

    u8 sprite;          
    u8  frame;
    u8 active;          
    u8 visible;         
    u8 sinking;         

    u8  laps;
    u8  pad1b;
};

struct dScMgPachinko_fx {
    s32 x;
    s32 y;
    u16 timer;
    u16 points;
    u8  active;
    u8  frame;
    u8  visible;
    u8  kind;
    u8  target;
    u8  pad11[0x3];
};

struct dScMgPachinko_flyer {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 sound;
    u16 delay;
    u8  active;
    u8  visible;
    u8  state;
    u8  facing;
    u8  passes;
    u8  pad1b;
};

struct dScMgPachinko_target {
    s32 x;
    s32 y;
    u8  active;
    u8  visible;
    u8  sprite;
    u8  pad0b;
};

struct dScMgPachinko_bg {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 timer;
    u8  active;
    u8  state;
};

typedef char dScMgPachinko_popup_size_must_be_0xc[sizeof(dScMgPachinko_popup) == 0xc ? 1 : -1];
typedef char dScMgPachinko_row_size_must_be_0x18[sizeof(dScMgPachinko_row) == 0x18 ? 1 : -1];
typedef char dScMgPachinko_pipe_size_must_be_0x1c[sizeof(dScMgPachinko_pipe) == 0x1c ? 1 : -1];
typedef char dScMgPachinko_fx_size_must_be_0x14[sizeof(dScMgPachinko_fx) == 0x14 ? 1 : -1];
typedef char dScMgPachinko_flyer_size_must_be_0x1c[sizeof(dScMgPachinko_flyer) == 0x1c ? 1 : -1];
typedef char dScMgPachinko_target_size_must_be_0xc[sizeof(dScMgPachinko_target) == 0xc ? 1 : -1];
typedef char dScMgPachinko_bg_size_must_be_0x14[sizeof(dScMgPachinko_bg) == 0x14 ? 1 : -1];

struct dScMgPachinko_c : dScMgBase_c {
    virtual ~dScMgPachinko_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void Deco_DrawAll();
    void Deco_UpdateAll();
    void Deco_ShowAll();
    void Deco_HideAll();
    void Bg_StateSinkOut(int);
    void Bg_StateScroll(int);
    void Bg_StateRiseIn(int);
    void Bg_StateWaiting(int);
    void Bg_Update();
    void Bg_Start();
    void Bg_Stop();
    void Target_DrawAll();
    void Target_ShowAll();
    void Target_HideAll();
    void Flyer_Draw();
    void Flyer_CheckHits(int);
    void Flyer_StateLeave(int);
    void Flyer_StatePause(int);
    void Flyer_StateCross(int);
    void Flyer_StateDescend(int);
    void Flyer_StateWaiting(int);
    void Flyer_Update();
    void Target_Choose();
    void Fx_DrawAll();
    void Fx_UpdateAll();
    void Fx_Spawn(int, int, int, int, int);
    void CheckTargetsLeft();
    void DrawScore();
    void DrawTopRecord();
    void Popup_DrawAll();
    void Popup_UpdateAll();
    void Popup_SpawnScore(int, unsigned short);
    void ClearAimLine();
    void PlotSubBg2Pixels(int, int, int);
    void DrawAimLine();
    void Pipe_DrawAll();
    void Pipe_SetAll(int);
    void Pipe_StateIdle(int);
    void Pipe_StateSink(int);
    void Pipe_StateRise(int);
    void Pipe_StatePick(int);
    void Pipe_UpdateAll();
    void Pipe_ResetAll();
    void Ball_DrawAll();
    void Ball_CountNearby(int);
    void Ball_CheckPipes(int);
    void Ball_AimAtTarget(int);
    void Ball_CheckFall(int);
    void Ball_StatePop(int);
    void Ball_StateSpinAway(int);
    void Ball_StateGlide(int);
    void Ball_StateDive(int);
    void Ball_StateDrift(int);
    void Ball_StateFall(int);
    void Ball_StateWaiting(int);
    void Ball_UpdateAll();
    void Ball_CheckHitByBobOmb(int);
    void SpawnWave();
    void BobOmb_ClearAll();
    void BobOmb_DrawAll();
    void BobOmb_UpdateAll();
    void CountLaunch();
    void BobOmb_StateWaitGrab(int);
    void BobOmb_StateAim(int);
    void BobOmb_StateFlying(int);
    void BobOmb_StateFallAway(int);
    void BobOmb_StateRemove(int);
    void UpdateNextBall();
    void ResetRound();

    static const int BALL_NUM = 30;
    dScMgPachinko_ball mBall[BALL_NUM];
    static const int POPUP_NUM = 30;
    dScMgPachinko_popup mPopup[POPUP_NUM];
    dScMgPachinko_row   mRow[3];
    dScMgPachinko_pipe  mPipe[2];

    static const int SHOT_NUM = 48;
    dScMgPachinko_shot mShot[SHOT_NUM];
    static const int FX_NUM = 30;
    dScMgPachinko_fx mFx[FX_NUM];

    dScMgPachinko_flyer  mFlyer[1];
    dScMgPachinko_target mTarget[4];
    dScMgPachinko_bg     mBg[1];
    s32 mPhase;
    s32 mLineErr;                     

    u16 mEndTimer;
    u8 pad_5c1a[0x2];
    u16 mNextBallDelay;
    u16 mUnused5c1e;
    u16 mBallsServed;   

    u16 mUnused5c22;
    u16 mWaveTimer;
    u16 mWaveSpawns;
    u16 mWaveLevel;
    u16 mHitPause;
    u8 pad_5c2c[0x3];
    u8 mAimShot; 

    u8 mUnused5c30; 
    u8 mUnused5c31; 
    u8 mPlayStarted; 

    u8 pad_5c33;
    u8 mFlyerOut; 

    u8 pad_5c35[0x3];
};

typedef char dScMgPachinko_c_size_must_be_0x5c38[sizeof(struct dScMgPachinko_c) == 0x5c38 ? 1 : -1];

#endif
