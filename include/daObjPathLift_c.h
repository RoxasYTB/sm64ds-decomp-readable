#ifndef DAOBJPATHLIFT_C_H
#define DAOBJPATHLIFT_C_H
#include "types.h"

#ifdef __cplusplus

#include "PathLift.h"
#include "dExtShadowModel_c.h"

struct daObjPathLift_c : dPathLiftActor_c {
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;
    u32 mSoundHandle;
    s32 mGroundY;
    u8 mTimer;

    virtual ~daObjPathLift_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    int UpdateModelMatrix();

    void UpdateShadow();
};

typedef char daObjPathLift_c_size_must_be_0x4b4[sizeof(daObjPathLift_c) == 0x4b4 ? 1 : -1];

#endif

#endif
