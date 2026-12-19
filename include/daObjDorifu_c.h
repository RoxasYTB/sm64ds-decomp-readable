#ifndef DAOBJDORIFU_C_H
#define DAOBJDORIFU_C_H

#include "types.h"

#include "dBgActor_c.h"
#include "dExtSimpleModel_c.h"
#include "SharedFilePtr.h"
#include "dBgW_KcMbg.h"

struct daObjDorifuResources {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

struct daObjDorifu_c : dBgActor_c {
    dExtSimpleModel_c mPlankModels[5];
    dBgW_KcMbg mPlankClsn[5];
    Matrix4x3 mPlatformMat;
    u8  mActivePlank;
    u8  mStepTimer;
    u8  mState;
    u8  mEventBit;

    virtual ~daObjDorifu_c() {}

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    s32 Behavior();

    s32 Render();

    s32 InitResources(daObjDorifuResources *resources);
    s32 CleanupResources(daObjDorifuResources *resources);
};

typedef char daObjDorifu_c_size_must_be_0xdcc[sizeof(daObjDorifu_c) == 0xdcc ? 1 : -1];
typedef char daObjDorifu_Resource_size_must_be_0xc[
    sizeof(daObjDorifuResources) == 0xc ? 1 : -1];

#endif
