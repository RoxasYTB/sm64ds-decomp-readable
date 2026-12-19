#ifndef DAOBJHATENABLOCK_C_H
#define DAOBJHATENABLOCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"

struct daObjHatenaBlock_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;

    s32 mBounceYOffs;
    s32 mHomePosY;
    s32 mFloorY;
    s32 mState;

    s16 mBounceAng;

    u16 mBounceTimer;
    s8 mStarTracked;
    u8 mStarId;

    u8 mHitterParam;
    u8 mContentType;

    dActor_c *mHeldActor;

    virtual ~daObjHatenaBlock_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void OnGroundPounded(dActor_c &other);
    void OnAttacked1(dActor_c &other);
    void OnKicked(dActor_c &other);
    void OnHitByMegaChar(daPly_c &player);
    void OnHitFromUnderneath(dActor_c &other);

    int IsHitBlocked();
    void SpawnCoinSpray(Vector3 *pos, int n, unsigned int speed, short baseAngle);
    void SpawnPrizeBobOmb();
    void SpawnPrizePowerUpItem();
    void SpawnPrizeFeather();
    void SpawnPrizeShell();
    void SpawnPrizeScaleUpKinoko();
    void SpawnPrize1Up();
    void SpawnPrizeStar();
    void SpawnPrizeCoins();
    void SpawnPrizeMarioCap(int p1, int p2);
    int GetFloorY();
    void UpdatePopped();
    void EnterPopped();
    void UpdateBouncing();
    void EnterBouncing();
    void UpdateIdle();
    void EnterIdle();
    void ChangeState(int i);
    void CallStateUpdate();
    void UpdateMeshCollider();
    void UpdateDropShadow();
    void UpdateModelMatrix();

    enum State {
        STATE_IDLE = 0,
        STATE_BOUNCING = 1,
        STATE_POPPED = 2    
    };

    enum Content {
        CONTENT_COINS = 0,
        CONTENT_STAR = 1,
        CONTENT_ONEUP = 2,
        CONTENT_SHELL = 3,
        CONTENT_SCALEUP_KINOKO = 4,
        CONTENT_POWER_UP_5 = 5,
        CONTENT_POWER_UP_6 = 6,
        CONTENT_POWER_UP_7 = 7
    };
};

typedef char daObjHatenaBlock_c_size_must_be_0x3f8[sizeof(daObjHatenaBlock_c) == 0x3f8 ? 1 : -1];

#endif

#endif
