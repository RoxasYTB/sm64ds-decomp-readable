#ifndef DAOBJWC_OBJ02_C_H
#define DAOBJWC_OBJ02_C_H
#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj02_c : dBgActor_c {
    s32 mTravelDist;
    u16 mStateTimer;
    u8 mTriggered;
    u8 mState;

    virtual ~daObjWc_Obj02_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(void *, daObjWc_Obj02_c *, dActor_c *);
};

typedef char daObjWc_Obj02_c_size_must_be_0x328[sizeof(daObjWc_Obj02_c) == 0x328 ? 1 : -1];

#endif

#endif
