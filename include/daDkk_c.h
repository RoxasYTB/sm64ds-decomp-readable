#ifndef DADKK_C_H
#define DADKK_C_H

#include "types.h"

#ifdef __cplusplus

#include "daDsnBase_c.h"

struct daDkk_c : daDsnBase_c {
    virtual ~daDkk_c() {}

    int InitResources();
    int Behavior();
    int OnAimedAtWithEgg();

    int StateTurn();
    void StateLandPause();
    void StateFall();
};

typedef char daDkk_c_size_must_be_0x3a0[sizeof(daDkk_c) == 0x3a0 ? 1 : -1];

#endif

#endif
