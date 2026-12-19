#ifndef DAOBJKB1BILLBOARD_C_H
#define DAOBJKB1BILLBOARD_C_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "game/actor/game_actor.h"

struct daObjKb1Billboard_c : dActor_c {
    dExtSimpleModel_c m_model;

    virtual ~daObjKb1Billboard_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Render();

private:

    void update_model_transform();
};

typedef char DaObjKb1BillboardCSizeMustBe0x124[
    sizeof(daObjKb1Billboard_c) == 0x124 ? 1 : -1];

#endif
