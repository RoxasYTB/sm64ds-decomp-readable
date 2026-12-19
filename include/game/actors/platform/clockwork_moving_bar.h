#ifndef DAOBJCTMECHA05_C_H
#define DAOBJCTMECHA05_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha05_c : dBgActor_c {
    Vector3 mHomePos;
    s32 mTravel;
    s32 mPrevTravel;
    u16 mStateTimer;
    u8 mState;
    u8 pad_337[0x1];
    s32 mGroundY;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMatrix;

    int CleanupResources();
    int InitResources();
    int Behavior();
    int Render();

    void UpdateShadow();
    void ResetToHome();

    virtual ~daObjCtMecha05_c() {}
};

typedef char daObjCtMecha05_c_size_must_be_0x394[sizeof(daObjCtMecha05_c) == 0x394 ? 1 : -1];

#endif

#endif
