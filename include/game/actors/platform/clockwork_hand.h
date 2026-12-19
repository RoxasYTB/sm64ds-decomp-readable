#ifndef DAOBJCTMECHA10_C_H
#define DAOBJCTMECHA10_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjCtMecha10_c : dBgActor_c {
    u16 mStepTimer;
    u16 mDirTimer;
    s16 mTargetAngleY;
    s16 mAngleYStep;
    s16 mUnusedAngleYStep;
    u8 pad_328[0x4];
    s32 mRotationState;

    virtual ~daObjCtMecha10_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
};

typedef char daObjCtMecha10_c_size_must_be_0x330[sizeof(daObjCtMecha10_c) == 0x330 ? 1 : -1];

#endif
