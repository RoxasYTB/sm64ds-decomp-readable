#ifndef PATHLIFT_H
#define PATHLIFT_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/path/path_cursor.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct dPathLiftActor_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtSimpleModel_c mModels[3];
    Vector3 mInitialPos;
    Vector3_16 mInitialAngle;
    Vector3_16 mPrevPathAngle;
    u16 mWaitTimer;
    u8  mAfterClsnRan;
    u8  mTriggerDelay;

    u8 mRespawnAfterFall;
    u8  pad_42d[0x3];
    PathPtr mPath;
    s32 mCurrPathNode;
    s32 mPathDirection;
    s32 mPathSpeed;
    s32 mFallStartY;
    u8  mFallDelay;
    u8  mFallBounceTimer;
    u16 mFallAngle;
    s32 mState;

    virtual ~dPathLiftActor_c() {}

    virtual void AfterClsn(int clsnResult);

    void StateWaitInit();
    void StateWait();
    void StatePathInit();
    void StatePath();
    void StateFallInit();
    void StateFall();
    void SetState(int state);
    void BaseInitResources();
    void ResetPath();
    void RenderPathModels();
    void UpdatePathModels();

    int HasNonzeroAngleZ() const;
    int Param10ModeIs1() const;
    int Param12ModeIs1() const;
    int Param08ModeIs2() const;
    int Param08ModeIs1Or2() const;
    int IsUnk42cSet() const;

    void BaseBehavior();
};

typedef char dPathLiftActor_c_size_must_be_0x450[
    sizeof(dPathLiftActor_c) == 0x450 ? 1 : -1];

#endif
