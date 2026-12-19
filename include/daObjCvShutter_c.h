#ifndef DAOBJCVSHUTTER_C_H
#define DAOBJCVSHUTTER_C_H

#include "types.h"
#include "daObjSwdoor_c.h"

struct daObjCvShutter_c : daObjSwdoor_c {
    virtual ~daObjCvShutter_c() {}
    virtual s32 Behavior();
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjCvShutter_c_size_must_be_0x324[sizeof(daObjCvShutter_c) == 0x324 ? 1 : -1];

#endif
