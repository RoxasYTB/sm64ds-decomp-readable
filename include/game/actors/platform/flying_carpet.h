#ifndef DAOBJRCCARPET_C_H
#define DAOBJRCCARPET_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/path_platform.h"
#include "engine/model/model_animated.h"

struct daObjRcCarpet_c : dPathLiftActor_c {
    dExtAnmModel_c mAnmModel;
    u8 pad_4b4[0x8];

    s32 mRideDipY;

    virtual ~daObjRcCarpet_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void UpdateModelTransform();

    void UpdateClsnTransform();
};

typedef char daObjRcCarpet_c_size_must_be_0x4c0[sizeof(daObjRcCarpet_c) == 0x4c0 ? 1 : -1];

#endif

#endif
