#ifndef DAOBJWC_OBJ05_C_H
#define DAOBJWC_OBJ05_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj05_c : dBgActor_c {
    s32 mRestPosY;

    s32 mSoundHandle;

    u16 mDwellTimer;

    u8 mPlayerOnTop;

    u8 mPrevPlayerOnTop;

    u8 mState;
    u8 pad_32d[0x3];

    virtual ~daObjWc_Obj05_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(void *, daObjWc_Obj05_c *, dActor_c *);
};

typedef char daObjWc_Obj05_c_size_must_be_0x330[sizeof(daObjWc_Obj05_c) == 0x330 ? 1 : -1];

#endif

#endif
