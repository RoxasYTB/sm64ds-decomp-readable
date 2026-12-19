#ifndef DAKIRAI_C_H
#define DAKIRAI_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"

#ifdef __cplusplus

#include "game/actor/game_actor.h"

struct daKirai_c : dActor_c {
    dExtSimpleModel_c mModel;
    dCcAcPos_c mdCcAcPos_c;
    u8 pad_164[0xc];
    s32 mStateIndex;
    Vector3 mHomePos;

    s32 mHomeHorzDist;
    s32 mHomeYOffset;

    u32 mOtherBombIDs[8];
    s32 mSlotIndex;
    u16 mTimer;
    u8 mOpacity;
    u8 pad_1af[0x1];

    virtual ~daKirai_c();

    int CleanupResources();
    int Behavior();
    int InitResources();
    int Render();

    void Disarm();
    int IsInTriggerRange(Vector3 *pos);
    void Explode();
    void UpdateModelTransform();
    void Rearm();
    void StateSpent();
    void StateExploding();
    void StateSwelling();
    void StateArmed();
};

typedef char daKirai_c_size_must_be_0x1b0[sizeof(daKirai_c) == 0x1b0 ? 1 : -1];

#endif

#endif
