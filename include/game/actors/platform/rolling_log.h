#ifndef DAOBJMARUTA_C_H
#define DAOBJMARUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct ResourceDescriptor;

struct daObjMaruta_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 mRestPos;
    Vector3 mHitPos;
    s32 mPathAngDiff;
    s16 mRollAngVel;
    u8 mHitTimer;
    u8 pad_33f;
    u16 mSoundTimer;
    u8 mHitByPlayer;
    u8 pad_343;

    virtual ~daObjMaruta_c() {}

    void OnHitByMegaChar(daPly_c &player);

    s32 Render();

    void UpdateModelTransform();

    void HandlePlayerContact(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    int CleanupResourcesFrom(ResourceDescriptor *arg);
    int UpdateRolling(const int *maxDist);
    int InitResourcesFrom(ResourceDescriptor *arg);

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;
    virtual s32 Behavior() = 0;
};

typedef char daObjMaruta_c_size_must_be_0x344[sizeof(daObjMaruta_c) == 0x344 ? 1 : -1];

#endif

#endif
