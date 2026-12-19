#ifndef ENEMYSWITCHTAG_H
#define ENEMYSWITCHTAG_H
#include "types.h"
#include "dActor_c.h"
#include "dCcAc_c.h"

struct daESwitch_c : dActor_c {
    dCcAc_c mdCcAc_c;

    u16 mHoldDuration;
    u16 mHoldTimer;
    u8 mIsReusable;
    u8 mEventID;

    virtual ~daESwitch_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
};

typedef char EnemySwitchTag_size_must_be_0x110[sizeof(daESwitch_c) == 0x110 ? 1 : -1];

typedef daESwitch_c EnemySwitchTag;

#endif
