#ifndef DAOBJBSWDOOR_C_H
#define DAOBJBSWDOOR_C_H

#include "base_types.h"
#include "game/actors/object/switch_shutter.h"

struct daObjBSwdoor_c : daObjSwdoor_c {
    virtual ~daObjBSwdoor_c() {}
    virtual s32 Behavior();
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjBSwdoor_c_size_must_be_0x324[sizeof(daObjBSwdoor_c) == 0x324 ? 1 : -1];

#endif
