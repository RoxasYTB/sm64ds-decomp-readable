#ifndef DAOBJICEBLOCK_C_H
#define DAOBJICEBLOCK_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daPly_c;

struct daObjIceBlock_c : dBgActor_c {
    dCcAc_c mCollider;
    u8 mMeltTimer;
    s32 mScale;
    u32 mParticleHandle1;
    u32 mParticleHandle2;
    dActor_c *mContainedActor;

    virtual ~daObjIceBlock_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnHitByMegaChar(daPly_c &player);
    virtual void Kill();

    void ReleaseStar();
};

typedef char daObjIceBlock_c_size_must_be_0x368[sizeof(daObjIceBlock_c) == 0x368 ? 1 : -1];

#endif
