#ifndef DAOBJWLPOLELIFT_C_H
#define DAOBJWLPOLELIFT_C_H
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"
#include "dCcAcPos_c.h"
#include "PathPtr.h"
#include "dExtShadowModel_c.h"

struct daObjWlPolelift_c : dActor_c {
    dExtSimpleModel_c model;
    dCcAcPos_c clsn;
    PathPtr path;
    s32  numNodes;
    s32  curNodeIdx;
    u8   pad_174[0xc];
    s32  moveSpeed;
    u16 bounceTimer;
    u8   pad_186[0x2];
    dExtShadowModel_c shadow;
    union Matrix4x3 dropShadowMtx;
    s32  groundY;

    virtual ~daObjWlPolelift_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateShadow();
    void UpdateModelTransform();
};

typedef char daObjWlPolelift_c_size_must_be_0x1e4[
    sizeof(daObjWlPolelift_c) == 0x1e4 ? 1 : -1];

#endif
