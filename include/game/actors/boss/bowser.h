#ifndef DAKPA_C_H
#define DAKPA_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

#include "game/actor/game_actor.h"

struct daKpa_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtAnmTexPat_c mTextureSequence;
    dBgCh_Actr mWithMeshClsn;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMtx;

    dCcAcPos_c mdCcAcPos_c;

    daPly_c *mTargetPlayer;
    daPly_c *mGrabbedPlayer;
    s32 mTailUniqueID;

    u32 mArenaBgUniqueID;

    Vector3 mHomePos;

    Vector3 mGroundNormal;

    Vector3 mLastGroundPos;

    Vector3 mFootPosA;
    Vector3 mFootPosB;
    s32 mDistToTarget;

    s32 mSwingSpeed;
    s32 mDistToCenter;
    s32 mAnimSpeed;
    u16 mTimer;
    u16 mStepCounter;
    u16 mFireTimer;
    s16 mSpinSpeed;
    u8  pad_404[0x2];
    s16 mAngleToTarget;
    s16 mAngleToCenter;
    u8  pad_40a[0x2];
    s32 mState;
    s32 mHoldState;
    u8  mVariantID;
    u8  mPickToggle;
    u8 mChooseJumpOnly;
    u8  pad_417[0x1];
    u32 mCondFlags;
    u8  mOpacity;
    u8  mTargetOpacity;
    s8  mHealth;
    u8  pad_41f[0x1];
    u16 mUnusedWord;
    u8  mAirborne;
    u8  mStep;
    u8 mTalkStep;
    u8  mHoldStep;
    u8  mDropsShadow;
    u8  mBounceOnLand;
    u8  mFireballShots;
    u8  mSkipIdleRoll;
    u8  mVanishChance;
    u8  mCapActorAlive;

    Vector3 mCamLookAt;
    Vector3 mCamPos;
    u8  mCutsceneStep;
    u8  mCutsceneTimer;
    u8  mFootfallLatch;
    u8  pad_447[0x1];
    s32 mParticleHandle;
    s32 mSoundHandle;
    s32 mSoundID;
    virtual ~daKpa_c();

    int InitResources();
    int CleanupResources();
    void OnPendingDestroy();
    int Behavior();
    int Render();

    void UpdateFootfalls();
    int GetMouthFireRow();
    void InitAnimation(int idx, int animFlags);
    int UpdateIntroCamera();
    void LoopLayDownAnimation();
    void SetTangible(int enable);
    void OnTailReleased();
    void InitFightState();
    void BowserLoop();
    void ThrownDroppedUpdate();
    void HeldUpdate();
    void FreeUpdate();
    int CheckFallenOffStage();
    void ActTiltLavaPlatform();
    void TiltPlatform(int tiltSpeed);
    void ActDead();
    int DeadFinalStageEnding();
    int DeadDefaultStageEnding();
    void DeadHide();
    int DeadTwirlUp();
    int DeadWaitForMario();
    void DeadBounce();
    void FlyBackDead();
    void SpawnCollectable();
    void ActDance();
    void ActJumpOntoStage();
    void SetGoalInvisible();
    void ActThrown();
    int CheckHitMine();
    void ActChargeMario();
    void ActTurnFromEdge();
    int TurnOnTimer(unsigned short minFrames, int turnStep);
    void ActSpitFireOntoFloor();
    void ActHitEdge();
    void ActQuickJump();
    void ActBigJump();
    void ShortSecondHop();
    int BowserLand();
    int SetAnimJump();
    void ActHitMine();
    void ActSpitFireIntoSky();
    void ActTeleport();
    void ActWalkToMario();
    void ActBreathFire();
    void ActDefault();
    void ActIdle();
    void ResetFallenOffStage();
    void BitsActions();
    void SetActBigJump();
    void BitsActionList();
    void BitfsActions();
    void BitdwActions();
    void ActIntroWalk();
    void ActWait();
    void RunIntroTalk();
    int SetAnimLookDownStopWalk();
    int SetAnimSlowGait();
    int SetAnimLookUpAndWalk();
    void UpdateModelMatrix();
    bool Bowser_IsAnimAtLastFrame();
    void BounceEffects(u16 *counter);
    void SpawnShockwave();
};

typedef char Bowser_size_must_be_0x454[sizeof(daKpa_c) == 0x454 ? 1 : -1];

#endif
