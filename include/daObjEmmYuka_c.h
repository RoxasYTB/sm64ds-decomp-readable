#ifndef DAOBJEMMYUKA_C_H
#define DAOBJEMMYUKA_C_H

#include "types.h"

#ifdef __cplusplus

#include "dBgActor_c.h"
#include "PathPtr.h"

struct daObjEmmYuka_c : dBgActor_c {
    u8 pad_31e[2];
    PathPtr mPath;
    s32 mNodeIndex;
    s32 mPathDir;

    virtual ~daObjEmmYuka_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
};

typedef char daObjEmmYuka_c_size_must_be_0x330[sizeof(daObjEmmYuka_c) == 0x330 ? 1 : -1];

#endif

#endif
