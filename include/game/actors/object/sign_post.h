#ifndef DAOBJTATEFUDA_C_H
#define DAOBJTATEFUDA_C_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_actor.h"

#ifndef PLAYER_FWD_DECLARED
#define PLAYER_FWD_DECLARED
struct daPly_c;
typedef struct daPly_c daPly_c;
#endif

#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"

struct daObjTatefuda_c : dBgActor_c {
    dCcAc_c mdCcAc_c;

    s32 mState;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    Vector3 mHomePos;
    s16 mHomeAngleX;
    s16 mHomeAngleY;
    s16 mHomeAngleZ;
    u8  pad_3c2[0x6];

    dBgCh_Actr mWithMeshClsn;

    u32 mParticleHandle1;
    u32 mParticleHandle2;
    u8  mBreakTimer;
    u8  mTalkStep;
    u8  mPoundsLeft;
    u8  mPoundCooldown;
    u8  mHidden;
    u8  mRespawnDelay;
    u8  pad_592[0x2];

    u8  mFlagSeen;
    u8  pad_595[0x3];

    daPly_c *mTalkingPlayer;

    daPly_c *mHoldingPlayer;

    daPly_c *mLastHolder;

    virtual ~daObjTatefuda_c() {}

    virtual void Kill();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void OnGroundPounded(dActor_c &other);
    void OnAttacked1(dActor_c &other);
    void OnHitByMegaChar(daPly_c &player);

    void SetState(int state);
    void UpdateState();
    void InitIdle();  void Idle();
    void InitTalk();  void Talk();
    void InitCarried();  void Carried();
    void InitThrown();   void Thrown();
    void InitDropped();  void Dropped();
    int  TryStartTalk();
    void CheckGrabOrBreak();
    void Reset();
    void UpdateShadowMatrix();
    void RebuildModelMatrix();
    void AttachToHolder();

    enum State {
        STATE_IDLE    = 0,
        STATE_TALK    = 1,
        STATE_CARRIED = 2,
        STATE_THROWN  = 3,
        STATE_DROPPED = 4
    };
};

typedef char daObjTatefuda_c_size_must_be_0x5a4[sizeof(daObjTatefuda_c) == 0x5a4 ? 1 : -1];

#endif
