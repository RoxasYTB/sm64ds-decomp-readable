#ifndef DAOBJRC_TIKUWA_C_H
#define DAOBJRC_TIKUWA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjRc_Tikuwa_c : dBgActor_c {
    u8 pad_31e[0x2];
    dBgCh_Actr mWithMeshClsn;
    Vector3 mHomePos;
    u8 mHadClsn;
    u8 mClsnTimer;
    u8 mState;

    virtual ~daObjRc_Tikuwa_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(void *, daObjRc_Tikuwa_c *, dActor_c *);
};

typedef char daObjRc_Tikuwa_c_size_must_be_0x4ec[sizeof(daObjRc_Tikuwa_c) == 0x4ec ? 1 : -1];

#endif

#endif
