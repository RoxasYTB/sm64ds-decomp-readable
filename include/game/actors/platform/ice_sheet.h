#ifndef DAOBJICEBOARD_C_H
#define DAOBJICEBOARD_C_H

#include "game/actor/terrain_actor.h"

struct daObjIceBoard_c : dBgActor_c {
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnGroundPounded(dActor_c &other);
    virtual void OnHitByMegaChar(daPly_c &player);
    virtual void Kill();

    virtual ~daObjIceBoard_c() {}
};

typedef char daObjIceBoard_c_size_must_be_0x320[sizeof(daObjIceBoard_c) == 0x320 ? 1 : -1];

#endif
