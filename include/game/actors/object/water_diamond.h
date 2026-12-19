#ifndef DAOBJWC_OBJ03_C_H
#define DAOBJWC_OBJ03_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"

struct daObjWc_Obj03_c : dActor_c {
    dExtSimpleModel_c mModel;
    dCcAc_c mCylinder;
    u32     mWaterID;
    u8      mWaterParam;
    u8      mActive;
    u8      pad_15e[0x2];

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void CheckClsnWithPlayer();
    void SetWaterID();
    void UpdateModelTransform();

    virtual ~daObjWc_Obj03_c() {}
};

typedef char daObjWc_Obj03_c_size_must_be_0x160[
    sizeof(daObjWc_Obj03_c) == 0x160 ? 1 : -1];

#endif
