#ifndef DAOBJDLPYRAMIDDUMMY_C_H
#define DAOBJDLPYRAMIDDUMMY_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjDlPyramidDummy_c : dActor_c {
    dCcAc_c  mCylinder;
    u32      mPyramidTopID;

    virtual ~daObjDlPyramidDummy_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
};

typedef char daObjDlPyramidDummy_c_size_must_be_0x10c[
    sizeof(daObjDlPyramidDummy_c) == 0x10c ? 1 : -1];

#endif
