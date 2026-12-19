#ifndef DAOBJCANNONSHUTTER_C_H
#define DAOBJCANNONSHUTTER_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjCannonShutter_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 mHomePos;
    u8 mOpening;
    u8 mOpenPhase;
    u8 mCannonOpen;

    virtual ~daObjCannonShutter_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
    void StartOpening();
};

typedef char
    daObjCannonShutter_c_size_must_be_0x330[sizeof(daObjCannonShutter_c) == 0x330 ? 1 : -1];

#endif

#endif
