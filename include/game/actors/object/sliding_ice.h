#ifndef DAOBJSLICEBLOCK_C_H
#define DAOBJSLICEBLOCK_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSlIceBlock_c : dBgActor_c {
    u16 mDelayTimer;
    u8 mNumToBigIce;
    u8 pad_321[0x3];
    s32 mMinPosY;
    s32 mSoundID;

    virtual ~daObjSlIceBlock_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    virtual void OnHitByMegaChar(daPly_c &player);
};

typedef char daObjSlIceBlock_c_size_must_be_0x32c[sizeof(daObjSlIceBlock_c) == 0x32c ? 1 : -1];

#endif
