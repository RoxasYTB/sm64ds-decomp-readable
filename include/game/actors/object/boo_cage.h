#ifndef DATBASKET_C_H
#define DATBASKET_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daTBasket_c : dEnemyBase_c {
    dCcAc_c           mdCcAc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c                  mShadowModel;
    s32                          mParticleID;
    u16 mSoundTimer;
    u8                           mMuteSecretSound;
    u8  pad_37f[0x1];

    virtual ~daTBasket_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateBasketShadow();
};

typedef char daTBasket_c_size_must_be_0x380[sizeof(daTBasket_c) == 0x380 ? 1 : -1];

#endif
