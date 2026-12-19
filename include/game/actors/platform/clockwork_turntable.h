#ifndef DAOBJCTKAITENDAI_C_H
#define DAOBJCTKAITENDAI_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtKaitendai_c : dBgActor_c {
    u8 mVariant;
    u8 pad_31f[0x1];
    s32 mGroundY;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;

    int CleanupResources();
    int InitResources();
    int Behavior();
    int Render();

    void UpdateShadow();

    virtual ~daObjCtKaitendai_c() {}
};

typedef char daObjCtKaitendai_c_size_must_be_0x37c[sizeof(daObjCtKaitendai_c) == 0x37c ? 1 : -1];

#endif

#endif
