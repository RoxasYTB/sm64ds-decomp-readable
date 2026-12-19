#ifndef DASTAR_C_H
#define DASTAR_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;
struct dCamera_c;

struct daStar_c : dEnemyBase_c {
    enum State {
        STATE_LAUNCH = 0,
        STATE_RISE = 1,
        STATE_FLY_TO_MARKER = 2,
        STATE_LAND = 3,
        STATE_IDLE = 4,
        STATE_COLLECT_BEGIN = 5,
        STATE_COLLECT_HOLD = 6,
        STATE_COLLECT_TALK = 7,
        STATE_BOUNCE = 8,
        STATE_WAIT_MARKER = 9,
        STATE_TOUCHED = 10,
        STATE_SAVE_MESSAGE = 11,
        STATE_PLAY_AND_END = 12,
        STATE_SPIN_AND_END = 13
    };

    enum Kind {
        KIND_0 = 0, KIND_1 = 1, KIND_2 = 2, KIND_3 = 3, KIND_4 = 4,
        KIND_5 = 5,
        KIND_6 = 6,   
        KIND_7 = 7,
        KIND_8 = 8,
        KIND_9 = 9
    };

    enum StarFlag {
        FLAG_NO_SPIN = 0x0001,
        FLAG_VISIBLE = 0x0002,

        FLAG_COLLECTED_MODEL = 0x0004,
        FLAG_NO_PICKUP = 0x0008,
        FLAG_WATER_MASK = 0x0030,
        FLAG_RELINK_MARKER = 0x0040,
        FLAG_SWITCH_STAR = 0x0080,
        FLAG_SWITCH_ON = 0x0100,
        FLAG_APPEARED = 0x0200,
        FLAG_ANSWER_MASK = 0x0c00,
        FLAG_COIN_REWARD = 0x1000
    };

    struct StarFlagBits {
        u16 noSpin : 1;
        u16 visible : 1;
        u16 collectedModel : 1;
        u16 noPickup : 1;
        u16 water : 2;
        u16 relink : 1;
        u16 switchStar : 1;
        u16 switchOn : 1;
        u16 appeared : 1;
        u16 answer : 2;
        u16 coinReward : 1;
        u16 pad_13 : 3;
    };

    enum WaterState {
        WATER_NONE = 0,
        WATER_TOUCH = 1,
        WATER_IN = 2
    };

    dCcAcPos_c    mdCc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel1;
    dExtAnmModel_c mAnmModel2;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3 mShadowMtx;

    s32 mGroundY;
    u32 mSoundObjID;
    u32  mMarkerID;
    daPly_c *mPlayer;
    s32  mKind;

    union {
        s32  mState;
        s32  mStateAlias;
    };
    s32 mHomeState;
    Vector3 mSafePos;

    Vector3 mHomePos;
    Vector3 mCamLookAt;
    Vector3 mCamPos;
    Vector3 mInitPos;
    s32  mMinPosY;
    s32 mWaterHeight;
    s32 mSoundObjSoundID;
    u16  mSeqTimer;
    u16  mAppearTimer;
    u16 mSparkleTimer;
    u16 mCamSeq;
    s8   mMarkerSlot;
    s8   mSavedAreaId;
    u8   mMarkerType;
    u8   mTalkStep;
    u8 mSoundObjMode;
    union {
        u8   mStarID;
        u8   mStarIDAlias;
    };
    u8 mSoundObj6State;
    union {
        u8   mInIceBlock;
        u8   mInIceBlockAlias;
    };
    u8 mIceChecked;
    u8   mMusicTimer;
    union {
        u16  mStarFlags;
        u16  mStarFlagsAlias;
        StarFlagBits mBits;
    };
    u8   pad_4a4[0x4];
    Vector3 mCenter;
    u32  mParticle[4];

    virtual ~daStar_c();

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    void AddStarMarker();
    void SetSwitchState(int r1);
    int Behavior();
    int CleanupResources();
    s32 InitResources();
    int Render();

    void ResetAppearance();
    void InitKind9();
    void InitKind8();
    void SpawnCollectSoundObj(int arg);
    void CheckIceBlock();
    void CollectNoPose(daPly_c *arg);
    void SeekNewMarker(daPly_c *player, int gate);
    u8 PickTalkState();
    void RelinkMarker();
    void LinkRandomFreeMarker();
    void StepCameraCutscene();
    void PlaceCameraOnRing(dCamera_c *cam);
    int PlaceCameraAtStarCamera(dCamera_c *cam);
    void ProbeGround();
    int RearmSoundObj6();
    void SpawnSoundObj6();
    void StopCollectSoundObj();
    void EmptyCollectTalkStep();
    Vector3 ComputeStarCenter();
    void UpdateSilverTrailEffect();
    void UpdateSparkleEffect();
    void SpawnPoseEffects();
    void SpawnCollectEffects();
    void UpdateTrailEffect();
    void DrawShadow();
    void UpdateModelMatrix();
    void FinishCollection();
    void UpdateWater();
    void OnBounceLand();
    void ReturnToHome();
    void CheckBounds();
    void MaybeAddStarMarker();
    void CollectByEgg(daPly_c *player);
    int Collect(daPly_c *player);
    void CheckPickup();
    void SetDefaultGravity();
    void StopMotion();
    void AimArcTo(Vector3 *p, int n);
    void FindMarker();
    int IsCollectTalkLevel();
    void StateSpinAndEnd();
    void StatePlayAndEnd();
    void StateWaitMarker();
    void StateBounce();
    void StateSaveMessage();
    void StateCollectTalk();
    void StateCollectHold();
    void StateCollectBegin();
    int PickCollectSoundID();
    void StateTouched();
    void StateIdle();
    void StateLand();
    void StateFlyToMarker();
    void StateRise();
    void StateLaunch();
};

typedef char PowerStar_size_must_be_0x4c4[sizeof(daStar_c) == 0x4c4 ? 1 : -1];

#endif
