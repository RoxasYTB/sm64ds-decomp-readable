#ifndef DAKRB_C_H
#define DAKRB_C_H
#include "base_types.h"
#include "game/actor/capturable_enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_material_anim.h"

struct daPly_c;

struct daKrb_c : dCapEnemy_c {
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dExtAnmMaterial_c mMaterialChanger;

    Vector3 mSafePos;

    Vector3 mHomePos;
    Vector3 mStuckCheckPos;
    s32 mState;
    daPly_c *mClosestPlayer;
    s32 mTargetUniqueID;

    s32 mDistToPlayer;

    s32 mTargetHorzSpeed;

    s32 mChaseRadius;

    s32 mSavedParam;
    u16 mHeadingHoldTimer;
    u16 mBounceCountdown;
    s16 mWanderRerollTimer;

    u16 mStuckTimer;

    u16 mUnstickTimer;

    s16 mInitAngleY;
    s16 mTargetAngleY;
    u8  pad_45e[0x2];
    s32 mGoombaType;
    u8  mRewardType;
    s8  mStarTracked;
    u8  mStarID;
    u8 mBounceCount;
    u8  mMoveFlags;
    u8  pad_469[0x3];
    u32 mLastHitFlags;
    u8  pad_470[0x4];

    u8  mMinionIndex;

    u8 mFreeRoamTimer;
    u8  pad_476[0x2];

    virtual ~daKrb_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int OnYoshiTryEat();
    void OnTurnIntoEgg(daPly_c &player);
    int OnAimedAtWithEgg();

    u32 GetParam1() const;

    void UpdateChaseRadius();
    void EnterTumble(dActor_c *actor);
    void CheckHazardBelow();
    void PlayFootstepSound();
    void RemoveSelf();
    void CheckGroundSurface();
    void SetHomePos(Vector3 *pos);
    void PayOutReward();
    void TrackSilverStar();
    int UpdateDeathState();
    int UpdateYoshiEatAndHit();

    void BeginJump();
    void ChooseTarget(fx32 distThresh);
    void ReactToCollision();
    void ActPause();
    void ActTumble();
    void ActAttackedMario();
    void UpdateWalk();
    void UpdateMinionWalk();
    void ActWalk();
    void UpdatePose();
    void ActJump();

    enum GoombaType {
        GOOMBA_SMALL = 0,
        GOOMBA_NORMAL = 1,
        GOOMBA_LARGE = 2,
        GOOMBA_KING_MINION = 3
    };

    enum State {
        STATE_WALK = 0,

        STATE_ATTACKED_MARIO = 1,
        STATE_JUMP = 2,

        STATE_TUMBLE = 3,

        STATE_PAUSE = 4
    };

    enum RewardType {
        REWARD_NONE = 0,
        REWARD_SILVER_STAR = 1,
        REWARD_SILVER_STAR_IF_CURRENT = 2,
        REWARD_SPENT = 3
    };

    enum DeathState {
        DEATH_NONE = 0,
        DEATH_STOMPED = 1,
        DEATH_PUNCHED = 2,
        DEATH_KICKED = 3,
        DEATH_FIRE = 4,
        DEATH_DIVE_OR_EGG =
            5,
        DEATH_EXPLOSION = 6,
        DEATH_HIT_20000 =
            7
    };

    enum CoinKind {
        COIN_NONE = 0,
        COIN_PLAIN = 1,
        COIN_RED = 2,
        COIN_BLUE = 3
    };

    enum MoveFlags {
        MOVE_AVOIDING = 1,
        MOVE_STEP_SOUND_LATCH = 2
    };
};

typedef char daKrb_c_size_must_be_0x478[sizeof(daKrb_c) == 0x478 ? 1 : -1];

#define KURIBO_PARAM_KING_MINION_NO_COIN 0xeeee
#define KURIBO_PARAM_KING_MINION 0xeeef

#endif
