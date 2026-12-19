#ifndef DABGSNWMN_C_H
#define DABGSNWMN_C_H
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daBgSnwmn_c : dActor_c {
    dExtSimpleModel_c mModel1;
    dExtSimpleModel_c mModel2;
    dExtAnmTexPat_c mTexSeq;
    dExtShadowModel_c mShadow;
    dCcAcPos_c mCylClsn;

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void UpdateModelTransform();

    virtual ~daBgSnwmn_c() {}
};

typedef char daBgSnwmn_c_size_must_be_0x1f0[sizeof(daBgSnwmn_c) == 0x1f0 ? 1 : -1];

#endif
