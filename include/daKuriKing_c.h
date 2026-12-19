#ifndef DAKURIKING_C_H
#define DAKURIKING_C_H

#include "types.h"
#include "dExtAnmModel_c.h"
#include "dBgCh_Actr.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmMaterial_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"
#include "dCcAcPos_c.h"

struct daKuriKing_c : dEnemyBase_c {
    dCcAcPos_c mdCc_cs[4];
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModels[3];

    Matrix4x3 mShadowMatrices[3];

    Matrix4x3 mBodyMatrix;
    Vector3 mCylClsnPos[3];
    dExtAnmMaterial_c mMaterialChanger;
    dExtAnmTexPat_c mTextureSequence;
    dExtAnmTexSRT_c mTextureTransformer;
    dBgCh_Actr mWithMeshClsn;
    daPly_c *mTalkPlayer;
    s32 mState;

    s32 mSpawnPosX;
    s32 mSpawnPosY;
    s32 mSpawnPosZ;
    s32 mMegaMushroomID;
    u8  pad_5e0[0x4];
    s32 mCurrentScale;
    s32 mGoombaTargetSpeed;
    s32 mTargetScale;
    s32 mDirection;
    s16 mWalkAngle;
    s16 mWalkSpeed;
    s16 mMaxWalkSpeed;
    s16 mScalePhase;
    u16 mTimer;
    u8  mLeftFootSteppedOnGround;
    u8  mRightFootSteppedOnGround;

    u8  mFoot2Latch;
    u8  mFoot1Latch;
    u8  mSpawnedCount;
    u8  mSubState;
    u8  mSizeIndex;
    u8  mHurtTimer;
    u8  pad_606;
    u8  mScaleSteps;
    u8  mNoShadow;
    u8  mLaunched;
    u8  mShouldRender;
    u8  mWaveFinished;
    u8  mMusicStarted;

    u8  pad_60d[0x3];

    virtual ~daKuriKing_c();

    virtual s32 Behavior();
    virtual s32 CleanupResources();

    virtual s32 InitResources();
    virtual s32 Render();

    void SetDefeatTalkCamera();
    void LaunchVanishCopies();
    void SetOtherCopiesShouldRender(u8 value);
    int SpawnVanishCopy();
    void UpdateDefeat();
    void EnterDefeat();
    void UpdateScaleChange();
    void EnterScaleChange();
    void UpdateMegaKnockback();
    void EnterMegaKnockback();
    void UpdateKnockback();
    void EnterKnockback();
    void UpdateSummonGoombas();
    void EnterSummonGoombas();
    void UpdatePlayerBehind();
    void UpdateWalk();
    void EnterWalk();
    void UpdateIntroTalkEnd();
    void UpdateIntroTalk();
    void ChangeState(int i);
    void UpdateState();
    int AdvanceMaterialChanger();
    int StepScaleTransition();
    int StopWalking();
    int FinishTurnAround();
    void TurnIfPlayerBehind();
    int CalcWalkAnimSpeed();
    void UpdateMaxWalkSpeed();
    void SpawnHitParticles(dActor_c *other, dCcAcPos_c *clsn, int mode);
    void HandleCylinderHits();
    void UpdateBodyMatrix();
    void UpdateCylindersAndFootsteps();
    void WalkAlongRing();
    void UpdateShadows();
    void UpdateModelMatrix();
    void UpdateAnimation();
    int IsAnimPlaying(int idx);
    void PlayAnim(int);
    int CleanupVanishResources();
    int RenderVanish();
    int BehaviorVanish();
    int InitVanishResources();
    Vector3 GoombaSpawnPos(int n_);
};

typedef char daKuriKing_c_size_must_be_0x610[sizeof(daKuriKing_c) == 0x610 ? 1 : -1];

#endif
