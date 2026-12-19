#ifndef DAOBJGURAGURA_C_H
#define DAOBJGURAGURA_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct ResourceDescriptor;

struct daObjGuragura_c : dBgActor_c {
    s32 mTilt[4];
    s32 mTiltTarget[4];
    u8 pad_340[0xc];
    u8 mBumped;
    u8 mSettleDelay;

    virtual ~daObjGuragura_c() {}

    s32 Render();
    s32 Behavior();

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    s32 InitResourcesFrom(ResourceDescriptor *descriptor);
    s32 CleanupResourcesFrom(ResourceDescriptor *descriptor);
    void UpdateModelMatrix();
    void TiltToward(unsigned char *rider);
    static void StoodOnCallback(void *collider, daObjGuragura_c *self, unsigned char *rider);
};

typedef char daObjGuragura_c_size_must_be_0x350[sizeof(daObjGuragura_c) == 0x350 ? 1 : -1];

#endif
