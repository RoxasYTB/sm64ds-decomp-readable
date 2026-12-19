#ifndef DAOBJBKBILLBOARD_C_H
#define DAOBJBKBILLBOARD_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daObjBkBillboard_c : dActor_c {
    dExtSimpleModel_c mModel;

    virtual ~daObjBkBillboard_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Render();

    void UpdateModelMatrix();
};

typedef char daObjBkBillboard_c_size_must_be_0x124[sizeof(daObjBkBillboard_c) == 0x124 ? 1 : -1];

#endif
