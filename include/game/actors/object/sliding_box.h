#ifndef DASLIDE_BOX_C_H
#define DASLIDE_BOX_C_H

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSlide_Box_c : dBgActor_c {
    dActor_c *mShip;
    dBgCh_Actr mWithMeshClsn;
    Vector3 mBasePos;
    fx32 mHorzPos;
    u32 mSoundID;
    u8 mState;
    u8 pad_4f5[0x3];

    virtual ~daSlide_Box_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModel();
};

typedef char daSlide_Box_c_size_must_be_0x4f8[
    sizeof(daSlide_Box_c) == 0x4f8 ? 1 : -1];

#endif
