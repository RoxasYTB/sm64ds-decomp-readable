#ifndef DAOBJBLOCKL_C_H
#define DAOBJBLOCKL_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

struct daObjSwitch_c;

#include "game/actor/terrain_actor.h"

struct daObjBlockL_c : dBgActor_c {
    u8 mBroken;
    u8 mPrevEventBit;
    u8 mEventID;
    u8  pad_321[0x1];

    u8 mStarID;

    s8 mTrackStarID;
    daObjSwitch_c *mSwitch;

    dActor_c *mLinkedActor;

    u8  mVariant;
    u8  pad_32d[0x3];

    virtual ~daObjBlockL_c();

    virtual void Kill();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void NotifyLinkedActor();
    bool HasNonzeroAngleX();

    void OnGroundPounded(dActor_c &other);
    void OnAttacked1(dActor_c &other);
    void OnAttacked2(dActor_c &other);
    void OnKicked(dActor_c &other);
    void OnHitByMegaChar(daPly_c &player);
};

typedef char daObjBlockL_c_size_must_be_0x330[sizeof(daObjBlockL_c) == 0x330 ? 1 : -1];

#endif
