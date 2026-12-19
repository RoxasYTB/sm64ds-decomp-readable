#ifndef DAOBJHMBSKT_C_H
#define DAOBJHMBSKT_C_H

#include "types.h"
#include "dBgActor_c.h"
#include "dBgCh_Actr.h"

struct dActor_c;

struct daObjHmBskt_c : dBgActor_c {
    dBgCh_Actr mWithMeshClsn;
    dActor_c *mStarActor;

    virtual ~daObjHmBskt_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void CheckLanding(dBgCh_Actr *);
};

typedef char daObjHmBskt_c_size_must_be_0x4e0[sizeof(daObjHmBskt_c) == 0x4e0 ? 1 : -1];

#endif
