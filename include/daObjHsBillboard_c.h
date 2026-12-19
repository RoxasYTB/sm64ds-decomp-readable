#ifndef DAOBJHSBILLBOARD_C_H
#define DAOBJHSBILLBOARD_C_H

#include "dExtSimpleModel_c.h"
#include "dActor_c.h"

struct daObjHsBillboard_c : dActor_c {
    dExtSimpleModel_c mModel;
    u8 mVariant;

    virtual ~daObjHsBillboard_c() {}

    virtual int InitResources();
    virtual int Render();
    virtual int CleanupResources();

    void UpdateModelTransform();
};

typedef char daObjHsBillboard_c_size_must_be_0x128[sizeof(daObjHsBillboard_c) == 0x128 ? 1 : -1];

#endif
