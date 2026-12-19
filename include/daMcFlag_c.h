#ifndef DAMCFLAG_C_H
#define DAMCFLAG_C_H
#include "types.h"
#include "dActor_c.h"
#include "dExtAnmModel_c.h"

struct daMcFlag_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    virtual ~daMcFlag_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daMcFlag_c_size_must_be_0x138[sizeof(daMcFlag_c) == 0x138 ? 1 : -1];

#endif
