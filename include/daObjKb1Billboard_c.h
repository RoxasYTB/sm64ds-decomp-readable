#ifndef DAOBJKB1BILLBOARD_C_H
#define DAOBJKB1BILLBOARD_C_H

#include "types.h"
#include "dExtSimpleModel_c.h"
#include "dActor_c.h"

struct daObjKb1Billboard_c : dActor_c {
    dExtSimpleModel_c mModel;

    virtual ~daObjKb1Billboard_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Render();

private:

    void UpdateModelTransform();
};

typedef char daObjKb1Billboard_c_size_must_be_0x124[
    sizeof(daObjKb1Billboard_c) == 0x124 ? 1 : -1];

#endif
