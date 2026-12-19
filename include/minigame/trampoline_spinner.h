#ifndef TRMP2SPINNER_H
#define TRMP2SPINNER_H

#include "base_types.h"
#include "engine/model/model_simple.h"

struct Trmp2Spinner {
    Trmp2Spinner();
    ~Trmp2Spinner();

    dExtSimpleModel_c mModel;
    Vector3 mScale;
    Vector3 mPos;
    Vector3 mVel;
    s16 mAngleZ;
    s16 mLifeTimer; 
};

typedef char Trmp2Spinner_size_must_be_0x78[sizeof(Trmp2Spinner) == 0x78 ? 1 : -1];

#endif
