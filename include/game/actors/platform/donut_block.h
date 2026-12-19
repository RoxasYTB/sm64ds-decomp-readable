#ifndef DAOBJRC_TIKUWA_C_H
#define DAOBJRC_TIKUWA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjRc_Tikuwa_c : dBgActor_c {
    u8 pad_31e[0x2];
    dBgCh_Actr m_with_mesh_clsn;
    Vector3 m_home_pos;
    u8 m_had_clsn;
    u8 m_clsn_timer;
    u8 m_state;

    virtual ~daObjRc_Tikuwa_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void on_stood_on(dActor_c *);
    static void StoodOnCallback(void *, daObjRc_Tikuwa_c *, dActor_c *);
};

typedef char DaObjRcTikuwaCSizeMustBe0x4ec[sizeof(daObjRc_Tikuwa_c) == 0x4ec ? 1 : -1];

#endif

#endif
