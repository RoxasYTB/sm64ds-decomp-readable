#ifndef DAOBJKUMO_C_H
#define DAOBJKUMO_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daObjKumo_c : dActor_c {
    dExtSimpleModel_c mModel;

    virtual ~daObjKumo_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelMatrix();
};

typedef char daObjKumo_c_size_must_be_0x124[sizeof(daObjKumo_c) == 0x124 ? 1 : -1];

#endif
