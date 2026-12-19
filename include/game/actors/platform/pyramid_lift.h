#ifndef DADPLIFT_C_H
#define DADPLIFT_C_H

#include "game/actor/terrain_actor.h"

struct daDpLift_c : dBgActor_c {
    dExtSimpleModel_c mModel2;
    Vector3 mBasePos;
    Vector3 mMarkerPositions[10];
    u16 mShakeTimer;
    u8 mState;
    u8 mHadClsn;
    u8 mNextMarker;
    u8 pad_3f9[0x3];

    virtual ~daDpLift_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void OnStoodOn(dActor_c *);
};

typedef char daDpLift_c_size_must_be_0x3fc[sizeof(daDpLift_c) == 0x3fc ? 1 : -1];

#endif
