#ifndef DAOBJBC_SWITCH_C_H
#define DAOBJBC_SWITCH_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjBC_Switch_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 mStopPosY;
    s32 mTickSound;
    u16 mCoinTimer;
    u16 mCoinTimerSeed;
    u8 mPressed;
    u8 mEventBit;
    s8 mHomeAreaId;

    virtual ~daObjBC_Switch_c() {}

    s32 Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void OnStoodOn(dActor_c *);
};

typedef char daObjBC_Switch_c_size_must_be_0x330[sizeof(daObjBC_Switch_c) == 0x330 ? 1 : -1];

#endif
