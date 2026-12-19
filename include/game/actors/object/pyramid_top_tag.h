#ifndef DAOBJDLPYRAMIDDUMMY_C_H
#define DAOBJDLPYRAMIDDUMMY_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjDlPyramidDummy_c : dActor_c {
    dCcAc_c  m_cylinder;
    u32      m_pyramid_top_id;

    virtual ~daObjDlPyramidDummy_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
};

typedef char DaObjDlPyramidDummyCSizeMustBe0x10c[
    sizeof(daObjDlPyramidDummy_c) == 0x10c ? 1 : -1];

#endif
