#ifndef DAOBJFM_BATTAN_C_H
#define DAOBJFM_BATTAN_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjFm_Battan_c : dBgActor_c {
    s16 mAngVelX;
    u16 mStateTimer;
    u8 mState;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;

    virtual ~daObjFm_Battan_c() {}
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

private:

    void UpdateShadow();
    void UpdateModelTransform();
};

typedef char daObjFm_Battan_c_size_must_be_0x37c[
    sizeof(daObjFm_Battan_c) == 0x37c ? 1 : -1];

#endif
