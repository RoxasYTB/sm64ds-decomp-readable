#ifndef DABBL_C_H
#define DABBL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daBbl_c : dEnemyBase_c {
    typedef int (daBbl_c::*StateFn)();

    struct State {
        StateFn mEnter;
        StateFn mExecute;
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    State *mState;
    Vector3 mSpawnPos;
    u8 mJumps;                

    u8 pad_311[0x3];
    s32 mFireParticle;  
    s32 mSmokeParticle;

    virtual ~daBbl_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();
    virtual s32 OnYoshiTryEat();

    int ExecuteJump();
    int EnterJump();
    int ExecuteFountain();
    int EnterFountain();
    int SetState(State *state);
};

typedef char daBbl_c_size_must_be_0x31c[sizeof(daBbl_c) == 0x31c ? 1 : -1];

#endif
