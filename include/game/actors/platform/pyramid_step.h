#ifndef DAOBJDPBROCK_C_H
#define DAOBJDPBROCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjDpBrock_c : dBgActor_c {
    u8  pad_31e[0x2];

    dExtSimpleModel_c mStepModel;
    u16 mStateTimer;
    u8  mState;
    u8  pad_373[0x1];

    Matrix4x3 mClsnMat2;

    virtual ~daObjDpBrock_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void UpdateStepClsnPosAndRot();
    void UpdateStepModelPosAndRotY();
};

typedef char daObjDpBrock_c_size_must_be_0x3a4[sizeof(daObjDpBrock_c) == 0x3a4 ? 1 : -1];

#endif

#endif
