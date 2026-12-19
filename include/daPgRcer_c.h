#ifndef DAPGRCER_C_H
#define DAPGRCER_C_H

#include "types.h"
#include "dExtAnmModel_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"
#include "PathPtr.h"
#include "dActor_c.h"

struct daPly_c;

struct daPgRcer_c;
typedef int (daPgRcer_c::*daPgRcerStateMethod)();

struct daPgRcerState {
    daPgRcerStateMethod init;
    daPgRcerStateMethod behavior;
};

typedef char daPgRcerState_size_must_be_0x10[
    sizeof(daPgRcerState) == 0x10 ? 1 : -1];

struct daPgRcer_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    PathPtr mPath;
    s32 mPathNodeIndex;
    daPgRcerState *mStateDesc;
    s32 mAction;
    daPly_c *mTalkPlayer;
    s32 mFallAccum;
    s32 mPathDist;
    u32 mSlideSound;
    u32 mDustParticle;
    s16 mTargetAngY;
    u8 mTalkWaitTimer;
    u8 mActionStep;
    u8 mPenguinCheckpoints;
    u8 mPlayerCheckpoints;
    u8 mPenguinFinished;
    u8 mPlayerFinished;
    u8 mPlayerCheated;
    u8 mPenguinWon;
    s8 mStarSlot;
    u8 pad_397;

    virtual ~daPgRcer_c() {}
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    int GetTargetSpeed(int playerLead);
    int IsNearPathNode(Vector3 *pos, unsigned int nodeIndex);
    void CheckFallCheat();
    int FollowPath();
    void AdvancePathNode();
    void UpdateFloorAndWalls(dBgCh_Actr *clsn);
    void UpdateModelMatrix();

    int StateShowFinalText();
    int InitStateShowFinalText();
    int StateFinishRace();
    int InitStateFinishRace();
    int StateRace();
    int InitStateRace();
    int StatePrepareForRace();
    int InitStatePrepareForRace();
    int StateShowInitText();
    int InitStateShowInitText();
    int StateWaitForMario();
    int InitStateWaitForMario();
    void CallStateBehavior();
    void CallStateInit();
    void SetState(int state);
};

typedef char daPgRcer_c_size_must_be_0x398[
    sizeof(daPgRcer_c) == 0x398 ? 1 : -1];

#endif
