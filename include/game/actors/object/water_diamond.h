#ifndef DAOBJWC_OBJ03_C_H
#define DAOBJWC_OBJ03_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"

struct daObjWc_Obj03_c : dActor_c {
    dExtSimpleModel_c m_model;
    dCcAc_c m_cylinder;
    u32     m_water_id;
    u8      m_water_param;
    u8      m_active;
    u8      pad_15e[0x2];

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void check_clsn_with_player();
    void set_water_id();
    void update_model_transform();

    virtual ~daObjWc_Obj03_c() {}
};

typedef char DaObjWcObj03CSizeMustBe0x160[
    sizeof(daObjWc_Obj03_c) == 0x160 ? 1 : -1];

#endif
