#ifndef DAOBJSEESAW_C_H
#define DAOBJSEESAW_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSeesaw_c : dBgActor_c {
    u8 mVariant;
    u8 pad_31f[0x1];
    s32 mTiltSound;
    s16 mAngleXSpeed;
    u8 mPoundedThisFrame;

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual ~daObjSeesaw_c();
    virtual void OnGroundPounded(dActor_c &other);

    int GetActorWeight(dActor_c *);
    int SpringAngle(short *, short *, int, short, short, short);
    void UpdateModelMatrix();
    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(void *, daObjSeesaw_c *, dActor_c *);
};

typedef char daObjSeesaw_c_size_must_be_0x328[sizeof(daObjSeesaw_c) == 0x328 ? 1 : -1];

#endif
