#ifndef DAIWANTE_C_H
#define DAIWANTE_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"

struct EyerokState;

struct daIwante_c : dBgActor_c {
    dCcAcPos_c mdCcAcPos_c;
    dExtBlendAnmModel_c mBlendAnmModel;
    dExtSimpleModel_c mModel2;
    dExtShadowModel_c mShadowModel;
    dExtAnmTexPat_c mTextureSequence;
    Matrix4x3 mShadowMtx;

    EyerokState *mState;

    daPly_c *mTalkPlayer;

    s32 mStateWork0;
    s32 mStateWork1;
    s32 mPartIdx;
    s32 mSubState;

    Vector3 mRestPos;
    Vector3 mSpawnPos;

    Vector3 mTargetPos;

    s32 mHorzAccelStep;
    u8  pad_4cc[0x4];

    u16 mTimer1;
    u16 mTimer2;

    u16 mDustCounter;
    u8  pad_4d6[0x2];

    s8  mHitPoints;

    u8  mPickCount;
    u8  pad_4da[0x2];

    Vector3 mDustPos[0x14];

    u32 mDustParticle1[0x14];
    u32 mDustParticle2[0x14];

    u16 mTexTimer;
    u8  mTexPhase;
    u8  pad_66f[0x3];
    u8  mStarId;
    s8  mStarTracked;
    dBgW_KcMbg mMeshCollider2;

    Matrix4x3 mClsnMat2;
    s32 mHandUniqueID1;
    s32 mHandUniqueID2;

    virtual ~daIwante_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int OnAimedAtWithEgg();

    int CheckAttacked();
    void SetRestHitVolume();
    void SetPoundHitVolume();
    void UpdateTexturePattern();
    void BeginVulnerable();
    void EndVulnerable();
    void SetLoweredPose();
    int WaitForHandsReady();
    int FollowPhase();
    int GetPlayerDepthBand();
    void PoundGround(int strength);
    int ClampToArena();
    int HandDefeatExecute();
    int HandDefeatEnter();
    int HandPattern9Execute();
    int HandPattern9Enter();
    int HandPattern8Execute();
    int HandPattern8Enter();
    int HandPattern7Execute();
    int HandPattern7Enter();
    int HandPattern6Execute();
    int HandPattern6Enter();
    int HandPattern5Execute();
    int HandPattern5Enter();
    int HandPattern4Execute();
    int HandPattern4Enter();
    int HandWaitingExecute();
    int HandWaitingEnter();
    int HandRiseExecute();
    int HandRiseEnter();
    int BodyPatternRunningExecute();
    int BodyPatternRunningEnter();
    s32 BodyPattern9Execute();
    int BodyPattern9Enter();
    int BodyPattern8Execute();
    int BodyPattern8Enter();
    s32 BodyPattern7Execute();
    int BodyPattern7Enter();
    s32 BodyPattern6Execute();
    int BodyPattern6Enter();
    s32 BodyPattern5Execute();
    int BodyPattern5Enter();
    int BodyPattern4Execute();
    int BodyPattern4Enter();
    int BodyDecisionExecute();
    int BodyDecisionEnter();
    int BodyTalkExecute();
    int BodyTalkEnter();
    int BodyDormantExecute();
    int BodyDormantEnter();
    int SetState(void *pv);
    void UpdateCollisionMatrix();
    void UpdateModelMatrices();

    void OnStoodOn(dActor_c *other);
    static void StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char Eyerok_size_must_be_0x874[sizeof(daIwante_c) == 0x874 ? 1 : -1];

#endif
