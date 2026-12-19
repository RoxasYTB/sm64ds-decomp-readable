#ifndef DAOBJC1_TRAP_C_H
#define DAOBJC1_TRAP_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjC1_Trap_c : dBgActor_c {
    dExtSimpleModel_c mDoorModel;
    Matrix4x3 mDoorMat;
    s32 mState;
    s32 mPlayerDist;
    s16 mOpenSpeed;
    u8 mTrapActive;
    u8 mIsSpawner;
    s32 mSpawnerID;

    virtual ~daObjC1_Trap_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void StateClosed();
    void StateOpening();
    void StateOpen();
    void StateClosing();
    void StateHeldOpen();
    daObjC1_Trap_c *GetSpawner();
    void UpdateCollisionTransform();
    void UpdateModelTransform();
    void OnCollision(dActor_c &other);
    static void StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char Trap_size_must_be_0x3b0[sizeof(daObjC1_Trap_c) == 0x3b0 ? 1 : -1];

#endif

#endif
