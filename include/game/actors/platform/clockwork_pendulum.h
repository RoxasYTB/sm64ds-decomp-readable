#ifndef DAOBJCTMECHA03_C_H
#define DAOBJCTMECHA03_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha03_c : dBgActor_c {
    s16 mSwingDir;
    s16 mSwingAccel;
    s16 mSwingAngle;
    s16 mSwingSpeed;
    u16 mSoundTimer;
    u16 mPauseTimer;
    s32 mGroundY;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;

    int CleanupResources();
    int InitResources();
    int Behavior();
    int Render();

    void UpdateShadow();
    int UpdateModelMatrix();

    virtual ~daObjCtMecha03_c() {}
};

typedef char daObjCtMecha03_c_size_must_be_0x388[sizeof(daObjCtMecha03_c) == 0x388 ? 1 : -1];

#endif

#endif
