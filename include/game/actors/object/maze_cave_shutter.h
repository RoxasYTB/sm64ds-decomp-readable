#ifndef DAOBJCVSHUTTER_C_H
#define DAOBJCVSHUTTER_C_H

#include "base_types.h"
#include "game/actors/object/switch_shutter.h"

struct daObjCvShutter_c : daObjSwdoor_c {
    virtual ~daObjCvShutter_c()
    { }
    virtual s32 Behavior();
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjCvShutterCSizeMustBe0x324[sizeof(daObjCvShutter_c) == 0x324 ? 1 : -1];

#endif
