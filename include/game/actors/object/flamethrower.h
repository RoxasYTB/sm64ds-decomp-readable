#ifndef DAOBJFLAMETHROWER_C_H
#define DAOBJFLAMETHROWER_C_H
#include "base_types.h"

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_position.h"
#include "engine/math/matrix_types.h"

struct daObjFlamethrower_c : dActor_c {
    dCcPos_c mColliders[12];
    Vector3 mFlamePositions[12];
    Matrix4x3 mTransform;
    u8 mState;
    u8 mActiveFlames;
    u16 mTimer;
    u32 mSoundHandle;

    virtual ~daObjFlamethrower_c() {}
    virtual int InitResources();
    virtual int Behavior();
};

typedef char Flamethrower_size_must_be_0x46c[sizeof(struct daObjFlamethrower_c) == 0x46c ? 1 : -1];

#endif
