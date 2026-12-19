#ifndef DATRS_C_H
#define DATRS_C_H
#include "base_types.h"

#include "game/actor/capturable_enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct BooFlags16 {
    u16 limitZ:1, carrying:1, followHeading:1, visible:1, canAppear:1,
        groundSeen:1, hitByParam3Player:1, defeated:1, mirrored:1,
        soundStarted:1, camHeld:1;
};
typedef char BooFlags16_size_must_be_0x2[sizeof(BooFlags16) == 0x2 ? 1 : -1];

struct daTrs_c : dCapEnemy_c {
    s32 mBooDefeatCount;
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr               mWithMeshClsn;
    dExtAnmModel_c mAnmModel;

    dExtSimpleModel_c mCarriedModel;
    dExtShadowModel_c                mShadowModel1;
    dExtShadowModel_c                mShadowModel2;

    daPly_c *mClosestPlayer;
    daPly_c *mTalkPlayer;
    dActor_c *mFoundActor;

    u32 mBigBooID;

    u32 mSpawnerID;

    u32 mCachedActorID;

    u32 mSpawnedActorID;

    u16 mCarriedID;
    u8  pad_4a2[0x2];

    Matrix4x3 mShadowMtx;
    Matrix4x3 mShadowMtx2;

    Vector3 mCarriedPos;

    Vector3 mCarriedScale;

    Vector3 mHomePos;

    Vector3 mLastGroundPos;

    Vector3 mClsnOff;

    Vector3 mClsnBase;

    Vector3 mTalkCamPos;
    Vector3 mTalkCamLook;

    Vector3 mCapPos;
    s16 mHomeAngleX;
    s16 mHomeAngleY;
    s16 mHomeAngleZ;
    u8  pad_576[0x6];

    s32 mSavedMusicVolume;
    s32 mDistToPlayer;

    s32 mClsnScale;

    s32 mSpeedJitter;
    s32 mTurnJitter;
    s32 mClsnRadius;
    s32 mClsnHeight;

    s32 mClsnZBias;
    s32 mLeashDist;

    s32 mChildDeaths;

    s32 mDeathMode;
    s32 mUnusedDeathWord;
    u32 mHurtDamage;
    s16 mAngleToPlayer;
    s16 mYawSnapshot;

    s16 mPreKnockbackAngleY;
    s16 mKnockbackAngleY;

    u16 mWobblePhase;

    s16 mCarriedAngleY;
    s16 mTargetAngleY;

    u16 mAttackTimer;

    u16 mChaseDelay;

    u16 mRelocateTimer;

    u16 mNextRelocateTimer;
    u16 mSoundCount;

    u8  mOpacity;
    u8  mTargetOpacity;

    u8  mHitPoints;
    u8  mSpawnCount;
    u8  mState;
    u8  mPrevState;
    u8  mSubState;

    u8  mVariant;
    s8  mAreaIdx;
    u8  mTalkStep;

    u8  mAttackRepeats;
    u8  mUnusedFlag;

    union {
        BooFlags16 mBooFlags;
        u16 mTrsFlags;
    };
    u8  pad_5d6[0x2];
    u32 mParticle0;
    u32 mParticle1;

    virtual ~daTrs_c();

    virtual int  OnYoshiTryEat();
    virtual int  OnAimedAtWithEgg();

    u32 GetParam1() const;

    int  Behavior();
    int  CleanupResources();
    int  InitResources();
    void OnPendingDestroy();
    int  Render();

    void UpdateClsnOffset();
    int IsPlayerBeyondLimit();
    void SpawnStarMarker();
    void BeginDefeat();
    unsigned char IsTrapOccupied();
    void UpdatePose();
    void UpdateModelAndShadow();
    void UpdateStarGatedPathBoo();
    void SetSecondaryCameraFocus();
    void UpdateChildSpawner();
    void UpdateCageBoo();
    void UpdateCageNonlethalHit();
    void UpdateCageDying();
    void UpdateCageBouncedOn();
    void UpdateCageChase();
    int UpdateCageInactive();
    void UpdateScriptedPathBoo();
    void UpdateKeyBigBoo();
    void UpdateKeyBooRelocate();
    void RelocateAwayFromPlayer();
    void UpdateKeyBooDefeated();
    void UpdateKeyBooHit();
    void UpdateKeyBooTalk();
    void UpdateKeyBooIntro();
    void UpdateKeyBooAttack();
    void UpdateKeyBooChase();
    void UpdateKeyBooInit();
    void UpdateBigBoo();
    void UpdateBigBooApproach();
    void UpdateBigBooDefeated();
    void UpdateBigBooHit();
    void SpawnKey();
    void AwardStarAndArmTrap();
    void AwardStarVeneer();
    void AwardStar();
    void UpdateBigBooBouncedOn();
    void UpdateBigBooChase();
    void UpdateBigBooInactive();
    void UpdateLeashedBoo();
    void UpdateBoo();
    void UpdateDefeated();
    void UpdateDying();
    void UpdateBouncedOn();
    void UpdateLeashedChase();
    void UpdateChase();
    void UpdateNonlethalHit();
    void UpdateEmerge();
    void UpdateCarriedItemPos();
    void HandleAttackStatus();
    void UpdateLeashedInactive();
    void UpdateInactive();
    void FindTrap(unsigned int id);
    void FindParentBigBoo();
    void ChaseMarioOnLeash(int unused, s16 a2, int a3);
    void ChaseMario(int a1, short a2, int a3);
    void SetVelFromPlayerVel(int a, int b);
    int DeadbandStep(int a1, int a2, int a3, int a4);
    int GetAttackStatus();
    int UpdateDuringDeath();
    int UpdateDuringNonlethalHit(int speed);
    int UpdateAfterBouncedOn(int arg);
    void ResetAfterHit();
    void ShakeAfterHit();
    void MoveDuringHit(int cond, int val);
    void SetMoveYawForDuringHit(int cond);
    int VanishOrAppear();
    void          EmptyOscillateStep();
    void Oscillate(int force);
    void ApproachTargetOpacityAndUpdateScale();
    void SpawnCourtyardBooTriplet();
    int ShouldBeActive();
    int ShouldBeStopped();
    void Stop();
};

typedef char daTrs_c_size_must_be_0x5e0[sizeof(daTrs_c) == 0x5e0 ? 1 : -1];

#endif
