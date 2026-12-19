#ifndef DAOBJPUSHBLOCK_C_H
#define DAOBJPUSHBLOCK_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct dActor_c;
struct daPly_c;

struct daObjPushblock_c : dBgActor_c {
    dBgCh_Actr mWithMeshClsn;
    Vector3 mHomePos;
    s32 mGroundY;
    u32 mSlideSound;
    dActor_c *mLinkedActor;

    virtual ~daObjPushblock_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void OnPushed(dActor_c &other);

    void OnHitByMegaChar(daPly_c &player);

    void Kill();
};

typedef char PushBlock_size_must_be_0x4f4[sizeof(daObjPushblock_c) == 0x4f4 ? 1 : -1];

#endif
