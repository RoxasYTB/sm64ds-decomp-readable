#ifndef DSCMGLUIGI_C_H
#define DSCMGLUIGI_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgLuigi_Penalty {
    fx32 x;
    fx32 y;
    fx32 velY;
    u16 timer;
    u8 pad_e[2];
    u8 active;
    u8 shown;
    u8 phase;
    u8 pad_13;
};
typedef char dScMgLuigi_Penalty_size_must_be_0x14[sizeof(dScMgLuigi_Penalty) == 0x14 ? 1 : -1];

struct dScMgLuigi_Curtain {
    fx32 x;
    fx32 y;
    fx32 velX;
    s32 sound;
    u16 delay;
    u16 count;
    u8 active;
    u8 shown;
    u8 state;
    u8 phase;
};
typedef char dScMgLuigi_Curtain_size_must_be_0x18[sizeof(dScMgLuigi_Curtain) == 0x18 ? 1 : -1];

struct dScMgLuigi_Reward {
    fx32 x;
    fx32 y;
    fx32 velY;
    u8 pad_c[3];
    u8 timer;
    u8 active;
    u8 phase;
    u8 sparks;
    u8 shown;
};
typedef char dScMgLuigi_Reward_size_must_be_0x14[sizeof(dScMgLuigi_Reward) == 0x14 ? 1 : -1];

struct dScMgLuigi_Iris {
    fx32 x;
    fx32 y;
    fx32 radius;
    s32 scale;
    u8 active;
    u8 state;
    u8 pad[2];
};
typedef char dScMgLuigi_Iris_size_must_be_0x14[sizeof(dScMgLuigi_Iris) == 0x14 ? 1 : -1];

struct dScMgLuigi_c : dScMgBase_c {
    virtual ~dScMgLuigi_c();
    virtual s32 InitResources();
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    enum SceneState { STATE_SETUP = 0, STATE_PLACE, STATE_PLAY, STATE_CATCH };

    enum PictureState {
        PICTURE_RESTART = 0,
        PICTURE_STOP,
        PICTURE_DRIFT_FIXED,
        PICTURE_DRIFT_BY_LEVEL,
        PICTURE_DRIFT_BY_COLUMN,
        PICTURE_DRIFT_BY_ROW,
        PICTURE_DRIFT_RANDOM,
        PICTURE_SWAY,
        PICTURE_BOUNCE,
        PICTURE_FLASH
    };

    enum CurtainState { CURTAIN_START = 0, CURTAIN_UPDATE, CURTAIN_SLOW };

    enum CurtainPhase { CURTAIN_BOUNCE = 0, CURTAIN_HOLD, CURTAIN_FAST };

    enum IrisState { IRIS_HOLD = 0, IRIS_GROW, IRIS_STOP };

    void BuildIrisTable(int i);
    void IrisStop(int idx);
    void IrisGrow(int idx);
    void IrisHold(int idx);
    void UpdateIris();
    void StartIris();
    void DrawReward();
    void UpdateReward();
    void StartReward(int i);
    void DrawCurtains();
    void CurtainStateSlow(int i);
    void CurtainStateFast(int i);
    void CurtainStateHold(int i);
    void CurtainStateBounce(int i);
    void CurtainUpdate(int i);
    void CurtainStart(int i);
    int CurtainsDone();
    void ResetCurtains();
    void DrawTimer();
    void TickTimer();
    void DrawPictures();
    void DrawPenalties();
    void UpdatePenalties();
    void AddPenalty(int idx);
    void DrawWantedIcon();
    void TickPictureFlash(int idx);
    void MovePictureBounce(int i);
    void MovePictureSway(int idx);
    void MovePictureDriftRandom(int idx);
    void MovePictureDriftByRow(int idx);
    void MovePictureDriftByColumn(int idx);
    void MovePictureDriftByLevel(int idx);
    void MovePictureDriftFixed(int idx);
    void WrapPicture(int i);
    void StopPicture(int idx);
    void RestartPicture(int idx);
    void UpdatePictures();
    void BeginCatch(int found);
    void CheckTouch();
    void PlaceBoardLayout();
    void PlaceNextPicture();
    void ChooseTarget();
    void ChooseBoard();
    void ResetBoard();
    void StateCatch();
    void StatePlay();
    void StatePlace();
    void StateSetup();

    static const int PENALTY_NUM = 16;
    dScMgLuigi_Penalty mPenalty[PENALTY_NUM];
    dScMgLuigi_Curtain mCurtain[2];
    dScMgLuigi_Reward mReward;
    dScMgLuigi_Iris mIris[1];

    static const int PICTURE_NUM = 120;
    fx32 mPosX[PICTURE_NUM];
    fx32 mPosY[PICTURE_NUM];
    fx32 mVelX[PICTURE_NUM];
    fx32 mVelY[PICTURE_NUM];
    s32 mState;
    u16 mMovePhase[PICTURE_NUM]; 
    u16 mBlink[PICTURE_NUM];
    u16 mLevelPhase[4];
    u16 mIconOn;
    u16 mIconX;
    u16 mIconY;
    u16 mCatchWait;
    s16 mUnusedTimer;
    s16 mUnusedCount;
    u8 pad_5170[2];
    u16 mTime;       

    u16 mBoard;
    u16 mPrevBoard;
    u8 mGrid[13][9];
    u8 mColDir[8];
    u8 mRowDir[6];
    u8 mTimeTick;
    u8 pad_51fc;
    u8 mKind[PICTURE_NUM];
    u8 mStarted[PICTURE_NUM];
    u8 mActive[PICTURE_NUM];
    u8 mCharacter[PICTURE_NUM];
    u8 mShown[PICTURE_NUM];
    u8 mFilled;
    u8 mTarget;         
    u8 mClears;
    u8 mBoardPending;
    u8 mFound;
    u8 mWanted;
};

typedef char dScMgLuigi_c_size_must_be_0x545c[sizeof(dScMgLuigi_c) == 0x545c ? 1 : -1];

#endif
