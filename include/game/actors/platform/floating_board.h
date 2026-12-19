#ifndef DAOBJFLOATBOARD_C_H
#define DAOBJFLOATBOARD_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct SharedFilePtr;
struct CLPS_Block;

struct daObjFloatBoard_c_Resources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

typedef char
    daObjFloatBoard_c_Resources_size_must_be_0x0c[sizeof(daObjFloatBoard_c_Resources) == 0x0c ? 1
                                                                                              : -1];

struct daObjFloatBoard_c : dBgActor_c {
    s32 mRestPosX;
    s32 mWaterY;
    s32 mRestPosZ;
    daObjFloatBoard_c_Resources *mFileTable;
    s32 mSinkOffset;
    s32 mBobOffset;
    s16 mBobPhase;
    u8 pad_33a[0x2];
    dActor_c *mRider;
    u8 pad_340[0x2];
    u16 mRiderTimeout;
    s32 mFallbackWaterY;

    virtual ~daObjFloatBoard_c() {}

    int CleanupResources();
    int Behavior();
    s32 Render();
    void UpdateModelMatrix();
    int UpdateWaterY();

    int InitResourcesFrom(daObjFloatBoard_c_Resources *resources);
    void OnStoodOn(dActor_c *rider);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);

    virtual int InitResources() = 0;
};

typedef char daObjFloatBoard_c_size_must_be_0x348[sizeof(daObjFloatBoard_c) == 0x348 ? 1 : -1];

#endif

#endif
