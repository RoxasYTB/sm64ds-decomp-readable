#ifndef DAOBJCTMECHA04_C_H
#define DAOBJCTMECHA04_C_H
#include "types.h"

#ifdef __cplusplus
#include "dBgActor_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmTexSRT_c.h"

struct daObjCtMecha04_c : dBgActor_c {
    dExtAnmTexSRT_c mTextureTransformer;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    s32 mBeltSpeed;
    s32 mTargetBeltSpeed;
    s32 mGroundY;
    s32 mSoundHandle;
    u16 mDirectionTimer;
    u8  mVariant;

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void UpdateShadow();

    void MoveActorOnBelt(dActor_c &actor);

    static void AfterClsnCallback(dBgW *collider, dActor_c *owner,
                                  dActor_c *other);

    virtual ~daObjCtMecha04_c() {}
};

typedef char daObjCtMecha04_c_size_must_be_0x3a0[
    sizeof(daObjCtMecha04_c) == 0x3a0 ? 1 : -1];

#endif

#endif
