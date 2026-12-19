#ifndef DABTN_C_H
#define DABTN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"

struct daBtn_c : dEnemyBase_c {
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3 mShadowMatrix;

    daPly_c *mPlayers[4];

    daPly_c *mPounder;

    s32                          mState;

    s32                          mResumeState;
    s16                          mTargetAngle;
    u8  pad_3ba[0x2];
    Vector3 mSpawnPos;

    s32                          mPitchSpeed;
    s32                          mUnusedPitchWordA;
    s32                          mUnusedPitchWordB;

    Vector3 mSafePos;

    s16                          mBodyPitch;
    s16                          mBodyYaw;
    s16                          mBodyRoll;
    s16                          mSpawnAngleX;
    s16                          mSpawnAngleY;
    s16                          mSpawnAngleZ;

    s32                          mNearestPlayer;
    s32                          mFrontPlayer;
    s32                          mNearestDist;
    s32                          mFrontDist;
    u16                          mSubTimer;
    u16                          mSavedStateTimer;
    u8                           mWobbleTimer;
    u8                           mHitPoints;
    u8                           mPounded;

    u8                           mTouched;
    u8                           mShouldRender;

    u8                           mCoinGiven;
    u8                           mCoinsLeft;
    u8 mPlayerSquashed;

    s8                           mTrackStarID;

    u8                           mStarID;
    u8                           mStepPlayed;
    u8                           mResumePending;
    u8                           mSubState;
    u8                           mSavedSubState;
    u8  pad_40e[0x2];

    s32                          mTipLift;
    u8                           mIsKing;
    u8  pad_415[0x3];
    dBgW_KcMbg           mMovingMeshCollider;

    Matrix4x3 mMeshMatrix;

    virtual ~daBtn_c() {}

    virtual s32   OnAimedAtWithEgg();
    virtual Vector3 OnAimedAtWithEggReturnVec();

    virtual void OnHitByMegaChar(daPly_c &player);

    s32 GetState() const;

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    typedef void (daBtn_c::*StateFunc)();

    void UpdateWaiting();
    void UpdateWalking();
    void UpdateKingWalking();
    void UpdateLeaningIn();
    void UpdateFallingOnFace();
    void UpdateSlammingDown();
    void UpdateGettingUp();
    void UpdateTurningBack();
    void UpdateDefeated();
    void UpdateKingBeaten();
    void UpdateWobbling();
    void UpdateKnockedOver();

    int PushNearestPlayer();

    int EnableClsnNearEgg();

    void OnHitByEgg(dActor_c *other);
    void TrackNearestPlayers();
    void UpdateClsnMatrix();
    void UpdateModelAndShadow();

    int IsClsnOutOfRange(int range);

    void OnStoodOn(dActor_c *other);
    static void StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
    void OnGround();
    void KingOnGround();
    void PlaySfxFromPoundAnimation();
};

typedef char daBtn_c_size_must_be_0x610[sizeof(daBtn_c) == 0x610 ? 1 : -1];

#endif
