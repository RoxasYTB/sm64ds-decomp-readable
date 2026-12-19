#ifndef DAOBJPILE_C_H
#define DAOBJPILE_C_H

#include "game/actor/terrain_actor.h"

struct daObjPile_c : dBgActor_c {
    u8 mStepsLeft;
    u8 mAttackCooldown;
    u8 mBusy;
    u8 pad_321[3];
    s32 mAngleDelta;
    s16 mPrevAngle;
    u8 pad_32a[2];

    dActor_c *mLinkedTag;

    virtual ~daObjPile_c();

    virtual s32 CleanupResources();
    virtual s32 Render();
    virtual s32 InitResources();
    virtual s32 Behavior();

    void OnGroundPounded(dActor_c &other);
    void OnHitByMegaChar(daPly_c &player);

    void NotifyTagPileGone();
    void Sink(int flag);
};

typedef char daObjPile_c_size_must_be_0x330[sizeof(daObjPile_c) == 0x330 ? 1 : -1];

#endif
