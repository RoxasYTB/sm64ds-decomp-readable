#ifndef DST_H
#define DST_H

#include "base_types.h"

struct Desc;
struct ElemA;
struct ElemB;

struct RuntimeModel {
    Desc *f0;
    ElemA *f4;
    ElemB *f8;
    ElemA *fc;
    int f10;

    void build_from_bmd(Desc *h, ElemA *arr);
};

#endif
