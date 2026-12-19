#ifndef DAOBJWAKAME_C_H
#define DAOBJWAKAME_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtAnmModel_c.h"

struct daObjWakame_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateModelTransform();

    virtual ~daObjWakame_c() {}
};

typedef char daObjWakame_c_size_must_be_0x138[sizeof(daObjWakame_c) == 0x138 ? 1 : -1];

#endif
