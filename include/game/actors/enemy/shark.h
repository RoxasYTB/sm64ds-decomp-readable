#ifndef DASHARK_C_H
#define DASHARK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daShark_c : dEnemyBase_c {
    typedef int (daShark_c::*StateFn)();

    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;

    StateFn *mState;
    Vector3 mClsnOffset;
    u8 pad_380[0x4];

    s32 mSwingPhase;
    s32 mPathID;
    s32 mPathNodeCount;
    s32 mPathNodeIdx;

    virtual ~daShark_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void CheckPlayerHit();

    static int StateSwim(daShark_c *);
    static int InitStateSwim(daShark_c *);
    int SetState(StateFn *);
    void UpdateModelMatrix();

    u8 pad_394[0xc];
};

typedef char daShark_c_size_must_be_0x3a0[sizeof(daShark_c) == 0x3a0 ? 1 : -1];

#endif
