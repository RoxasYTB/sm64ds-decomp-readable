#ifndef DAOBJBKBILLBOARD_C_H
#define DAOBJBKBILLBOARD_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daObjBkBillboard_c : dActor_c {
    dExtSimpleModel_c m_model;

    virtual ~daObjBkBillboard_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Render();

    void update_model_matrix();
};

typedef char DaObjBkBillboardCSizeMustBe0x124[sizeof(daObjBkBillboard_c) == 0x124 ? 1 : -1];

#endif
