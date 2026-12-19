#ifndef DAKPA3BG_C_H
#define DAKPA3BG_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daKpa3Bg_c : dBgActor_c {
    s32 mKoopaUniqueId;
    u16 mTimer;
    u16 mPhase;
    u8  mState;
    u8  mVariant;
    u8  mActive;
    u8  mTouchedKoopa;

    virtual ~daKpa3Bg_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void StateStart();
    void StateCheck();
    void StateFall();

    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char daKpa3Bg_c_size_must_be_0x32c[sizeof(daKpa3Bg_c) == 0x32c ? 1 : -1];

#endif
