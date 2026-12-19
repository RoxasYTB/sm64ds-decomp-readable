#ifndef DAOBJHMBSKT_C_H
#define DAOBJHMBSKT_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct dActor_c;

struct daObjHmBskt_c : dBgActor_c {
    dBgCh_Actr m_with_mesh_clsn;
    dActor_c* m_star_actor;

    virtual ~daObjHmBskt_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void check_landing(dBgCh_Actr*);
};

typedef char DaObjHmBsktCSizeMustBe0x4e0[sizeof(daObjHmBskt_c) == 0x4e0 ? 1 : -1];

#endif
