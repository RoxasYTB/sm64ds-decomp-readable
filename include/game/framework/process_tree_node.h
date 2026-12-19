#ifndef FLISTNODE_H
#define FLISTNODE_H

#include "base_types.h"

struct fBase_c;

struct FLiNdBaC {
    FLiNdBaC* prev;
    FLiNdBaC* next;
    fBase_c* owner;

    FLiNdBaC(fBase_c* owner_)
        : prev(0)
        , next(0)
        , owner(owner_)
    { }
    ~FLiNdBaC();
};

typedef char FLiNdBaCSizeMustBe0x0c[sizeof(FLiNdBaC) == 0x0c ? 1 : -1];

struct FLiNdBaPrC {
    FLiNdBaPrC* prev;
    FLiNdBaPrC* next;
    fBase_c* owner;
    u16 current_priority;
    u16 next_priority;

    ~FLiNdBaPrC();
};

typedef char FLiNdBaPrCSizeMustBe0x10[sizeof(FLiNdBaPrC) == 0x10 ? 1 : -1];

#endif
