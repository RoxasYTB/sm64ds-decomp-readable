#ifndef DAOBJBLOCKS_C_H
#define DAOBJBLOCKS_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifndef PLAYER_FWD_DECLARED
#define PLAYER_FWD_DECLARED
struct daPly_c;
typedef struct daPly_c daPly_c;
#endif

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjBlockS_c : dBgActor_c {
    dBgCh_Actr mWithMeshClsn;

    Vector3 mFloorNormal;
    Vector3 mHomePos;

    Vector3 mCarryOffset;
    s16 mHomeAngleX;
    s16 mHomeAngleY;
    s16 mHomeAngleZ;
    u8  pad_506[0x2];
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMtx;
    s32 mState;
    dCcAcPos_c mdCcAcPos_c1;
    dCcAcPos_c mdCcAcPos_c2;

    daPly_c *mHoldingPlayer;

    dActor_c *mPrevHolder;

    s32 mGroundY;

    s32 mClsnYOffsetTarget;
    s32 mClsnYOffset;

    u32 mSlideSoundHandle;
    u32 mParticleHandle1;
    u32 mParticleHandle2;
    u8  mBounceCount;

    u8 mWallCooldown;
    u8  mBreakTimer;
    u8  mCoinsPaid;

    virtual ~daObjBlockS_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    virtual int  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual void OnGroundPounded(dActor_c &other);
    virtual void Kill();

    void UpdateBroken();
    void EnterBroken();
    void UpdateInMouth();
    void EnterInMouth();
    void UpdateBouncing();
    void EnterBouncing();
    void UpdateSpitOut();
    void EnterSpitOut();
    void UpdateThrown();
    void EnterThrown();
    void UpdateCarried();
    void EnterCarried();
    void UpdateIdle();
    void EnterIdle();
    void SetState(int state);
    void CallStateUpdate();
    int IsOnWaterFloor();
    int IsTouchingCrusher();
    void ResetToHome();
    void SpawnBreakCoins();
    void HandleHits();
    void HandleWallHit();
    int UpdateFloorContact();
    void UpdateDropShadow();
    void UpdateMeshCollider();
    void UpdateModelMatrix();

    enum State {
        STATE_IDLE = 0,
        STATE_CARRIED = 1,
        STATE_THROWN = 2,
        STATE_SPIT_OUT = 3,
        STATE_BOUNCING = 4,
        STATE_IN_MOUTH =
            5,
        STATE_BROKEN = 6
    };
};

typedef char daObjBlockS_c_size_must_be_0x608[sizeof(daObjBlockS_c) == 0x608 ? 1 : -1];

#endif
