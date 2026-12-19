#ifndef DFDWIPE_C_H
#define DFDWIPE_C_H

#include "dFdColor_c.h"
#include "dExtSimpleModel_c.h"

struct dFdWipe_c : dFdColor_c {
    dExtSimpleModel_c model;

    dFdWipe_c();

    virtual ~dFdWipe_c();
    virtual void AdvanceFade();

    void LoadAndSetFile(u16 ov0ID);
};

typedef char dFdWipe_c_size_must_be_0x60[sizeof(dFdWipe_c) == 0x60 ? 1 : -1];

#endif
