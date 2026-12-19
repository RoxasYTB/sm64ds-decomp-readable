#ifndef DAOBJWC_OBJ04_C_H
#define DAOBJWC_OBJ04_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj04_c : dBgActor_c {
    dExtSimpleModel_c mModel2;
    Matrix4x3 mClsnMat2;
    u16 mStateTimer;
    u8 mState;
    u8 mVisible;
    u8 mEventID;

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void UpdateClsnMatrix();
    void UpdateModelMatrix();

    virtual ~daObjWc_Obj04_c() {}
};

typedef char daObjWc_Obj04_c_size_must_be_0x3a8[sizeof(daObjWc_Obj04_c) == 0x3a8 ? 1 : -1];

#endif

#endif
